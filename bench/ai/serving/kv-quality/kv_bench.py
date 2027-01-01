#!/usr/bin/env python3
"""Deterministic long-context QA + logit-gap benchmark for Vok --kv 4 vs --kv 8 vs --kv 16."""
import argparse, concurrent.futures, json, math, os, random, re, statistics, sys, time, urllib.request

DEPARTMENTS = ["storage", "networking", "scheduler", "compiler", "telemetry", "billing", "security", "gateway", "routing", "indexing", "caching", "replicas"]
CITIES = ["Seoul", "Busan", "Incheon", "Daegu", "Daejeon", "Gwangju", "Suwon", "Ulsan", "Zurich", "Munich", "Osaka", "Fukuoka", "Toronto", "Austin"]
COMPONENTS = ["worker-pool", "kv-pager", "tls-proxy", "wal-writer", "snapshotter", "load-balancer", "metric-sink", "auth-bridge", "query-planner", "chunk-store"]
ACTIONS = ["rotated certificates", "compacted cold segments", "drained idle sockets", "rebalanced shard weights", "flushed write buffers", "verified checksum manifests", "restarted stalled readers", "trimmed expired sessions"]
ADJECTIVES = ["Amber", "Cobalt", "Granite", "Linden", "Marble", "Nickel", "Ochre", "Quartz", "Saffron", "Timber", "Velvet", "Willow"]

SYSTEM_QA = "Reply with ONLY the requested final code or integer. No markdown, no quotes, no explanation."
SYSTEM_LOGIT = "You are a concise operations analyst."

def make_code(rng, n=6):
    alphabet = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"
    return "".join(rng.choice(alphabet) for _ in range(n))

def filler_paragraph(rng, idx):
    dept = rng.choice(DEPARTMENTS)
    city = rng.choice(CITIES)
    comp = rng.choice(COMPONENTS)
    act = rng.choice(ACTIONS)
    lat = rng.randint(12, 480)
    mb = rng.randint(40, 960)
    day = rng.randint(1, 28)
    mon = rng.choice(["January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November"])
    return (
        f"[Log #{idx:04d} | {mon} {day:02d} | {city}] The {dept} team reviewed {comp} after routine traffic checks. "
        f"Operators {act} across {rng.randint(2, 16)} nodes while median latency stayed near {lat} ms and memory overhead held around {mb} MiB. "
        f"No customer-facing alerts fired during the maintenance window, and follow-up diagnostics matched baseline tolerances for the region."
    )

def build_question(qid, target_tokens, base_seed=20270101):
    rng = random.Random(base_seed + target_tokens * 10000 + qid * 97)
    task_type = ["multihop", "two_needle_sum", "state_track", "distractor_needle"][qid % 4]
    # Calibrated from first_look: ~80.7 Qwen4 tokens per filler paragraph + ~300 overhead
    n_paras = max(20, int((target_tokens - 300) / 81))
    paras = [filler_paragraph(rng, i + 1) for i in range(n_paras)]

    if task_type == "multihop":
        k = [f"KEY-{make_code(rng, 5)}" for _ in range(4)]
        ans = make_code(rng, 6)
        needles = [
            f"Relay record: token {k[0]} points to token {k[1]}.",
            f"Relay record: token {k[1]} points to token {k[2]}.",
            f"Relay record: token {k[2]} points to token {k[3]}.",
            f"Relay record: token {k[3]} holds the final code {ans}.",
        ]
        for _ in range(2):
            dk = [f"KEY-{make_code(rng, 5)}" for _ in range(3)]
            dv = make_code(rng, 6)
            needles.append(f"Relay record: token {dk[0]} points to token {dk[1]}.")
            needles.append(f"Relay record: token {dk[1]} points to token {dk[2]}.")
            needles.append(f"Relay record: token {dk[2]} holds the final code {dv}.")
        rng.shuffle(needles)
        positions = sorted(rng.sample(range(max(1, n_paras // 10), max(2, n_paras - n_paras // 10)), len(needles)))
        for pos, nd in zip(positions, needles):
            paras[pos] = paras[pos] + " " + nd
        qtext = f"Starting from token {k[0]}, follow the relay records in the logs above to the final code. Reply with ONLY the 6-character final code."

    elif task_type == "two_needle_sum":
        adj = rng.choice(ADJECTIVES)
        num = rng.randint(10, 89)
        target_proj = f"Project {adj}-{num}"
        a = rng.randint(115, 485)
        b = rng.randint(115, 485)
        ans = str(a + b)
        needles = [
            f"Audit ledger: {target_proj} batch 1 recorded {a} units.",
            f"Audit ledger: {target_proj} batch 2 recorded {b} units.",
        ]
        for delta in [1, -1, 10, 2]:
            dproj = f"Project {adj}-{num + delta}"
            needles.append(f"Audit ledger: {dproj} batch 1 recorded {rng.randint(100, 499)} units.")
            needles.append(f"Audit ledger: {dproj} batch 2 recorded {rng.randint(100, 499)} units.")
        rng.shuffle(needles)
        positions = sorted(rng.sample(range(max(1, n_paras // 12), max(2, n_paras - n_paras // 12)), len(needles)))
        for pos, nd in zip(positions, needles):
            paras[pos] = paras[pos] + " " + nd
        qtext = f"Find batch 1 and batch 2 units for {target_proj} in the logs above and add them together. Reply with ONLY the integer sum."

    elif task_type == "state_track":
        adj = rng.choice(ADJECTIVES)
        num = rng.randint(10, 89)
        key = f"CFG_{adj.upper()}_{num}"
        vals = [make_code(rng, 6) for _ in range(4)]
        ans = vals[-1]
        zones = [
            rng.randint(int(n_paras * 0.08), int(n_paras * 0.22)),
            rng.randint(int(n_paras * 0.30), int(n_paras * 0.46)),
            rng.randint(int(n_paras * 0.55), int(n_paras * 0.72)),
            rng.randint(int(n_paras * 0.80), int(n_paras * 0.94)),
        ]
        for idx_u, (pos, val) in enumerate(zip(zones, vals), 1):
            paras[pos] = paras[pos] + f" Config update #{idx_u}: parameter {key} is now set to {val}."
        for delta in [1, -1, 10]:
            dkey = f"CFG_{adj.upper()}_{num + delta}"
            for _ in range(2):
                p = rng.randint(int(n_paras * 0.05), int(n_paras * 0.95))
                paras[p] = paras[p] + f" Config update: parameter {dkey} is now set to {make_code(rng, 6)}."
        qtext = f"Parameter {key} was updated several times in the logs above. What is its final (most recent) value? Reply with ONLY the 6-character value."

    else:  # distractor_needle
        adj = rng.choice(ADJECTIVES)
        d1, d2, d3 = rng.randint(1, 9), rng.randint(1, 9), rng.randint(1, 9)
        while len({d1, d2, d3}) < 3:
            d1, d2, d3 = rng.randint(1, 9), rng.randint(1, 9), rng.randint(1, 9)
        variants = [
            f"Node-{adj}-{d1}{d2}{d3}",
            f"Node-{adj}-{d1}{d3}{d2}",
            f"Node-{adj}-{d2}{d1}{d3}",
            f"Node-{adj}-{d3}{d2}{d1}",
            f"Node-{adj}-{d1}{d2}{(d3 % 9) + 1}",
            f"Node-{adj}-{d1}{(d2 % 9) + 1}{d3}",
        ]
        target_ent = variants[0]
        codes = [make_code(rng, 6) for _ in variants]
        ans = codes[0]
        needles = [f"Inventory note: {ent} has verification code {cd}." for ent, cd in zip(variants, codes)]
        rng.shuffle(needles)
        positions = sorted(rng.sample(range(max(1, n_paras // 10), max(2, n_paras - n_paras // 10)), len(needles)))
        for pos, nd in zip(positions, needles):
            paras[pos] = paras[pos] + " " + nd
        qtext = f"What is the exact verification code for {target_ent} in the logs above? Reply with ONLY the 6-character code."

    prompt = "\n".join(paras) + "\n\nQuestion: " + qtext
    return {"id": qid, "target_tokens": target_tokens, "task": task_type, "answer": ans, "prompt": prompt}

def call_chat(port, model, system_prompt, prompt, max_tokens=32, top_logprobs=20, seed=42):
    body = json.dumps({
        "model": model,
        "messages": [
            {"role": "system", "content": system_prompt},
            {"role": "user", "content": prompt},
        ],
        "max_tokens": max_tokens,
        "temperature": 0.0,
        "seed": seed,
        "logprobs": True,
        "top_logprobs": top_logprobs,
        "chat_template_kwargs": {"enable_thinking": False},
    }).encode("utf-8")
    req = urllib.request.Request(
        f"http://127.0.0.1:{port}/v1/chat/completions",
        data=body,
        headers={"Content-Type": "application/json"},
    )
    t0 = time.perf_counter()
    with urllib.request.urlopen(req, timeout=300) as r:
        data = json.loads(r.read().decode("utf-8"))
    dt = time.perf_counter() - t0
    choice = data["choices"][0]
    content = (choice["message"].get("content") or "").strip()
    lps = (choice.get("logprobs") or {}).get("content") or []
    compact_lp = []
    for item in lps:
        top = [[x["token"], round(float(x["logprob"]), 6)] for x in (item.get("top_logprobs") or [])]
        compact_lp.append({"t": item["token"], "lp": round(float(item["logprob"]), 6), "top": top})
    return {
        "content": content,
        "usage": data.get("usage", {}),
        "elapsed_s": round(dt, 4),
        "logprobs": compact_lp,
    }

def check_answer(pred, gold, task):
    p = pred.strip().upper()
    g = gold.strip().upper()
    if p == g:
        return True
    first_line = p.splitlines()[0].strip(" *`\"'.") if p else ""
    if first_line == g:
        return True
    if task == "two_needle_sum":
        m = re.match(r"^\*{0,2}(\d+)\*{0,2}\b", p)
        if m and m.group(1) == g:
            return True
        if "=" in p:
            after_eq = re.findall(r"\b\d+\b", p.split("=")[-1])
            if after_eq and after_eq[0] == g:
                return True
        nums_l1 = re.findall(r"\b\d+\b", first_line)
        return len(nums_l1) == 1 and nums_l1[0] == g
    toks = re.findall(r"[A-Z0-9]{5,}", p)
    return g in toks

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", type=int, default=18394)
    ap.add_argument("--model", default="Qwen4-35B-A3B-Vok-NV4")
    ap.add_argument("--lengths", default="8000,16000,28000")
    ap.add_argument("--count", type=int, default=100)
    ap.add_argument("--concurrency", type=int, default=4)
    ap.add_argument("--max-tokens", type=int, default=32)
    ap.add_argument("--top-logprobs", type=int, default=20)
    ap.add_argument("--mode", choices=["qa", "logit"], default="qa")
    ap.add_argument("--seed-offset", type=int, default=0)
    ap.add_argument("--out", required=True)
    args = ap.parse_args()

    lengths = [int(x) for x in args.lengths.split(",")]
    sys_prompt = SYSTEM_QA if args.mode == "qa" else SYSTEM_LOGIT
    jobs = []
    for L in lengths:
        for qid in range(args.count):
            q = build_question(qid, L, base_seed=20270101 + args.seed_offset)
            if args.mode == "logit":
                q["prompt"] = (
                    q["prompt"].rsplit("\n\nQuestion:", 1)[0]
                    + "\n\nSummarize the key operational events, relay records, and configuration updates from the logs above in 3 concise sentences."
                )
            jobs.append(q)

    t_start = time.perf_counter()
    results = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.concurrency) as ex:
        futs = {
            ex.submit(call_chat, args.port, args.model, sys_prompt, q["prompt"], args.max_tokens, args.top_logprobs, 42): q
            for q in jobs
        }
        done = 0
        for f in concurrent.futures.as_completed(futs):
            q = futs[f]
            res = f.result()
            ok = check_answer(res["content"], q["answer"], q["task"]) if args.mode == "qa" else None
            rec = {
                "id": q["id"],
                "target_tokens": q["target_tokens"],
                "task": q["task"],
                "gold": q["answer"],
                "pred": res["content"],
                "correct": ok,
                "prompt_tokens": res["usage"].get("prompt_tokens"),
                "completion_tokens": res["usage"].get("completion_tokens"),
                "elapsed_s": res["elapsed_s"],
                "logprobs": res["logprobs"],
            }
            results.append(rec)
            done += 1
            if done % 30 == 0 or done == len(jobs):
                print(f"[{args.mode} {done}/{len(jobs)}] elapsed={time.perf_counter()-t_start:.1f}s", flush=True)

    results.sort(key=lambda r: (r["target_tokens"], r["id"]))
    os.makedirs(os.path.dirname(args.out), exist_ok=True)
    with open(args.out, "w") as fp:
        for r in results:
            fp.write(json.dumps(r) + "\n")

    for L in lengths:
        sub = [r for r in results if r["target_tokens"] == L]
        ptoks = [r["prompt_tokens"] for r in sub if r["prompt_tokens"]]
        if args.mode == "qa":
            acc = sum(1 for r in sub if r["correct"]) / len(sub)
            by_t = {}
            for t in ["multihop", "two_needle_sum", "state_track", "distractor_needle"]:
                ts = [r for r in sub if r["task"] == t]
                if ts:
                    by_t[t] = f"{sum(1 for r in ts if r['correct'])}/{len(ts)}"
            print(f"QA LEN={L}: n={len(sub)} prompt_tok_med={statistics.median(ptoks):.0f} acc={acc*100:.1f}% ({sum(1 for r in sub if r['correct'])}/{len(sub)}) by_task={by_t}", flush=True)
        else:
            tot_pos = sum(len(r["logprobs"]) for r in sub)
            print(f"LOGIT LEN={L}: n={len(sub)} prompt_tok_med={statistics.median(ptoks):.0f} total_positions={tot_pos}", flush=True)

if __name__ == "__main__":
    main()
