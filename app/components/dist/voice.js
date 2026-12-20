// src/voice.js
var e = .015, t = 120, n = 800;
function r(e) {
	return e.split(/[?#]/, 1)[0].toLowerCase().endsWith(".mp4");
}
function i() {
	return {
		loudSince: 0,
		quietSince: 0,
		recording: !1,
		playing: !1,
		queue: [],
		heard: /* @__PURE__ */ new Set(),
		thinking: !1
	};
}
function a(e) {
	let t = 0;
	for (let n of e) t += n * n;
	return e.length === 0 ? 0 : Math.sqrt(t / e.length);
}
function o(t, n, r) {
	let i = n > e;
	if (i ? (t.quietSince = 0, t.loudSince ||= r) : (t.loudSince = 0, t.quietSince ||= r), i && !t.recording && r - t.loudSince >= 120) {
		let e = t.playing || t.queue.length > 0;
		return t.recording = !0, e && (t.playing = !1, t.queue = []), e ? "barge" : "record";
	}
	return t.recording && !i && r - t.quietSince >= 800 ? (t.recording = !1, t.thinking = !0, "send") : "";
}
function s(e, t, n = !1) {
	for (let r of t) e.heard.has(r) || (e.heard.add(r), !n && !e.recording && e.queue.push(r));
}
function c(e) {
	return e.playing || e.queue.length === 0 ? "" : (e.playing = !0, e.thinking = !1, e.queue.shift());
}
function l(e) {
	let t = /* @__PURE__ */ new DataView(/* @__PURE__ */ new ArrayBuffer(2 * e.length));
	for (let n = 0; n < e.length; n++) t.setInt16(2 * n, Math.round(Math.max(-1, Math.min(1, e[n])) * 32767), !0);
	return t.buffer;
}
function u(e) {
	let t = new DataView(e), n = new Float32Array(t.byteLength >> 1);
	for (let e = 0; e < n.length; e++) n[e] = t.getInt16(2 * e, !0) / 32768;
	return n;
}
function d(e, t) {
	let n = {};
	try {
		n = JSON.parse(e || "{}");
	} catch {
		n = {};
	}
	let r = (t || "en").slice(0, 2).toLowerCase();
	return { character: {
		...n,
		language: [
			"en",
			"ko",
			"ja",
			"zh"
		].includes(r) ? r : "en"
	} };
}
function f(e, t, n) {
	let r = e > t ? e : t + .05;
	return {
		start: r,
		next: r + n
	};
}
function p(e) {
	if (!Number.isFinite(e) || e <= 0) return 0;
	let t = 20 * Math.log10(e);
	return Math.max(0, Math.min(1, (t + 52) / 37));
}
var m = [
	["scroll_down", [
		"scroll down",
		"page down",
		"스크롤 내려",
		"아래로 내려",
		"아래로 스크롤",
		"下にスクロール",
		"下へ",
		"向下滚动",
		"往下滑"
	]],
	["scroll_up", [
		"scroll up",
		"page up",
		"스크롤 올려",
		"위로 올려",
		"위로 스크롤",
		"上にスクロール",
		"上へ",
		"向上滚动",
		"往上滑"
	]],
	["pause_ai", [
		"pause ai",
		"you took control",
		"take over",
		"일시정지",
		"내가 할게",
		"인수",
		"一時停止",
		"手動に切り替え",
		"暂停"
	]],
	["resume_ai", [
		"resume ai",
		"carry on",
		"keep going",
		"다시 계속",
		"재개",
		"이어서 해",
		"再開",
		"続けて",
		"继续"
	]],
	["stop", [
		"stop now",
		"halt",
		"cancel action",
		"멈춰",
		"중단",
		"그만",
		"止まって",
		"中止",
		"停止"
	]]
];
function h(e) {
	let t = String(e || "").trim().toLowerCase().replace(/[.!?。！？]+$/g, "");
	if (!t) return "";
	for (let [e, n] of m) if (n.some((e) => t === e || t.startsWith(`${e} `))) return e;
	return "";
}
function g(e) {
	return e.recording ? "listening" : e.playing ? "speaking" : e.thinking ? "thinking" : "listening";
}
var _ = class extends (globalThis.HTMLElement ?? Object) {
	connectedCallback() {
		this.st = i(), s(this.st, this.urls(), !0), this.watch = new MutationObserver(() => {
			s(this.st, this.urls()), this.play();
		}), this.watch.observe(this, {
			subtree: !0,
			childList: !0,
			attributes: !0,
			attributeFilter: ["data-url"]
		}), this.button = this.querySelector("button[data-talk]"), this.button && !this.button.dataset.wired && (this.button.dataset.wired = "1", this.button.addEventListener("click", () => {
			this.opening || (this.stream ? this.recorder?.state === "recording" ? this.finish() : this.end() : this.dataset.call ? this.call() : this.begin());
		}));
	}
	disconnectedCallback() {
		this.watch?.disconnect(), this.end();
	}
	urls() {
		return [...this.querySelectorAll("li[data-url]")].map((e) => e.dataset.url);
	}
	say(e) {
		let t = this.querySelector("[data-state][aria-live]");
		t && (t.textContent = e);
	}
	show(e, t) {
		let n = this.querySelector(".ui-orb"), r = Math.max(0, Math.min(100, Math.round(t)));
		n && (n.dataset.state = e, n.style.setProperty("--level", String(r))), this.dataset.s = e, this.button?.setAttribute("aria-pressed", this.stream ? "true" : "false"), this.drawWave(e, r / 100);
	}
	drawWave(e, t) {
		let n = this.querySelector("canvas[data-wave]");
		if (!n || typeof n.getContext != "function") return;
		let r = n.getContext("2d");
		if (!r) return;
		let i = n.width || 104, a = n.height || 26;
		r.clearRect(0, 0, i, a);
		let o = e === "listening" || e === "speaking", s = globalThis.matchMedia?.("(prefers-reduced-motion: reduce)")?.matches || !o ? 0 : performance.now() * .004, c = o ? Math.max(.08, t) : .04, l = getComputedStyle(this).color || "#6366f1";
		for (let e = 0; e < 2; e++) {
			r.beginPath();
			let t = a * .72;
			r.moveTo(0, a);
			for (let n = 0; n <= i; n += 2) {
				let o = n / i, l = Math.sin(o * Math.PI), u = Math.sin(o * (9 + e * 4) + s * (1 + e * .35)) * .5 + Math.cos(o * 17 - s * .7) * .5, d = t - Math.abs(u) * l * a * .56 * c * (e === 0 ? 1 : .7);
				r.lineTo(n, d);
			}
			r.lineTo(i, a), r.closePath(), r.globalAlpha = e === 0 ? .35 : .85, r.fillStyle = l, r.fill();
		}
		r.globalAlpha = 1;
	}
	async microphone() {
		this.opening = !0;
		try {
			if (!navigator.mediaDevices?.getUserMedia) throw Error("Microphone access requires HTTPS or localhost.");
			let e = await navigator.mediaDevices.getUserMedia({ audio: {
				echoCancellation: !0,
				noiseSuppression: !0
			} });
			if (!this.isConnected) {
				for (let t of e.getTracks()) t.stop();
				return !1;
			}
			return this.stream = e, !0;
		} catch (e) {
			return this.say(e && e.message || "The microphone is not allowed. Allow it in the browser to talk."), !1;
		} finally {
			this.opening = !1;
		}
	}
	async begin() {
		if (await this.microphone()) {
			if (this.audio = new AudioContext(), this.audio.state === "suspended") try {
				await this.audio.resume();
			} catch {}
			this.meter = this.audio.createAnalyser(), this.meter.fftSize = 1024, this.audio.createMediaStreamSource(this.stream).connect(this.meter), this.samples = new Float32Array(this.meter.fftSize), this.say("Listening"), this.tick();
		}
	}
	async call() {
		if (!await this.microphone()) return;
		let e = new URL(this.dataset.call, location.href);
		e.protocol = e.protocol === "https:" ? "wss:" : "ws:", this.socket = new WebSocket(e), this.socket.binaryType = "arraybuffer", this.words = "", this.say("Calling"), this.show("thinking", 0), this.socket.onopen = () => this.socket.send(JSON.stringify(d(this.dataset.character, document.documentElement.lang))), this.socket.onclose = () => {
			this.stream && this.end();
		}, this.socket.onmessage = (e) => {
			if (typeof e.data != "string") {
				this.hear(u(e.data));
				return;
			}
			let t = JSON.parse(e.data);
			if (t.type === "started" && this.started(t.rate), t.type === "text") {
				this.words = (this.words + t.text).slice(-160), this.say(this.words.trim());
				let e = h(t.text);
				e && (this.dispatchEvent(new CustomEvent("voice-command", { detail: {
					command: e,
					text: t.text
				} })), e === "pause_ai" ? this.dispatchEvent(new CustomEvent("voice-pause")) : e === "resume_ai" && this.dispatchEvent(new CustomEvent("voice-resume")));
			}
			t.type === "error" && (this.say(t.message), this.end());
		};
	}
	async started(e) {
		if (this.audio = new AudioContext({ sampleRate: e }), this.audio.state === "suspended") try {
			await this.audio.resume();
		} catch {}
		if (!this.stream || !this.audio) return;
		this.at = 0;
		let t = this.audio.createMediaStreamSource(this.stream), n = Math.max(160, Math.round(e * .02));
		if (this.audio.audioWorklet && typeof AudioWorkletNode == "function") try {
			let e = `class P extends AudioWorkletProcessor{constructor(){super();this.b=new Float32Array(${n});this.n=0;}process(i){const c=i[0]&&i[0][0];if(!c)return true;for(let k=0;k<c.length;k++){this.b[this.n++]=c[k];if(this.n>=this.b.length){this.port.postMessage(this.b);this.b=new Float32Array(${n});this.n=0;}}return true;}}registerProcessor("vok-pcm",P);`, r = URL.createObjectURL(new Blob([e], { type: "application/javascript" }));
			try {
				await this.audio.audioWorklet.addModule(r);
			} finally {
				URL.revokeObjectURL(r);
			}
			if (!this.audio || !this.stream) return;
			let i = new AudioWorkletNode(this.audio, "vok-pcm");
			i.port.onmessage = (e) => {
				let t = e.data;
				t && (this.socket?.readyState === WebSocket.OPEN && this.socket.send(l(t)), this.speaking || this.show("listening", p(a(t)) * 100));
			}, t.connect(i), i.connect(this.audio.destination), this.tap = i, this.say("");
			return;
		} catch {}
		this.tap = this.audio.createScriptProcessor(2048, 1, 1), this.tap.onaudioprocess = (e) => {
			let t = e.inputBuffer.getChannelData(0);
			this.socket?.readyState === WebSocket.OPEN && this.socket.send(l(t)), this.speaking || this.show("listening", p(a(t)) * 100);
		}, t.connect(this.tap), this.tap.connect(this.audio.destination), this.say("");
	}
	hear(t) {
		if (!this.audio) return;
		let n = this.audio.createBuffer(1, t.length, this.audio.sampleRate);
		n.copyToChannel(t, 0);
		let r = this.audio.createBufferSource();
		r.buffer = n, r.connect(this.audio.destination);
		let i = f(this.at, this.audio.currentTime, n.duration);
		r.start(i.start), this.at = i.next;
		let o = a(t);
		this.speaking = o > e / 2, this.speaking && this.show("speaking", p(o) * 100);
	}
	finish() {
		cancelAnimationFrame(this.frame);
		let e = this.recorder;
		if (e?.state === "recording") {
			let t = e.onstop;
			e.onstop = () => {
				try {
					t?.();
				} finally {
					this.end();
				}
			}, e.stop();
		} else this.end();
	}
	end() {
		this.socket &&= (this.socket.onclose = null, this.socket.close(), null), this.tap?.disconnect(), this.tap = null, this.speaking = !1, cancelAnimationFrame(this.frame), this.recorder?.state === "recording" && (this.recorder.onstop = null, this.recorder.stop()), this.recorder = null, this.stream?.getTracks().forEach((e) => e.stop()), this.stream = null, this.audio?.close(), this.audio = null, this.hush(), this.st.recording = !1, this.show("idle", 0), this.say("");
	}
	tick() {
		this.frame = requestAnimationFrame(() => this.tick()), this.meter.getFloatTimeDomainData(this.samples);
		let e = a(this.samples), t = o(this.st, e, performance.now());
		t === "barge" && (this.hush(), this.dispatchEvent(new CustomEvent("stop"))), (t === "barge" || t === "record") && this.record(), t === "send" && this.recorder?.stop(), this.show(g(this.st), p(e) * 100);
	}
	record() {
		let e = [];
		this.recorder = new MediaRecorder(this.stream), this.recorder.ondataavailable = (t) => t.data.size > 0 && e.push(t.data), this.recorder.onstop = () => {
			this.recorder = null;
			let t = e[0]?.type || "audio/webm";
			this.send(new File(e, `voice.${t.includes("ogg") ? "ogg" : t.includes("mp4") ? "m4a" : "webm"}`, { type: t }));
		}, this.recorder.start(250);
	}
	send(e) {
		let t = this.querySelector("input[type=file]");
		if (!t || e.size === 0) return;
		let n = new DataTransfer();
		n.items.add(e), t.files = n.files, t.dispatchEvent(new Event("change", { bubbles: !0 })), this.dispatchEvent(new CustomEvent("said")), this.say("Thinking");
	}
	play() {
		let e = c(this.st);
		if (e === "") return;
		let t = (this.dataset.stage ? document.querySelector(this.dataset.stage) : null) || this.closest(".vok-studio")?.querySelector(".vok-character-stage"), n = r(e) ? t?.querySelector("[data-character-video]") : null;
		this.activeStage = n ? t : null, this.player = n || new Audio(), this.player.src = e, n && (t.dataset.playing = "true");
		let i = () => {
			this.activeStage && (this.activeStage.dataset.playing = "ended"), this.activeStage = null, this.st.playing = !1, this.player = null, this.play();
		};
		this.player.onended = i, this.player.onerror = i, this.player.play().catch(() => {
			this.say("Tap the video to play this response."), n || i();
		});
	}
	hush() {
		this.player && (this.player.onended = null, this.player.onerror = null, this.player.pause(), this.player.removeAttribute("src"), this.player.load()), this.activeStage && (this.activeStage.dataset.playing = "false"), this.activeStage = null, this.player = null;
	}
};
globalThis.customElements?.define("vok-voice", _);
export { e as LOUD, n as PAUSE_MS, t as START_MS, s as arrived, o as frame, r as isVideo, a as level, i as listening, p as loudnessDb, h as matchQuickVoiceCommand, c as next, d as opening, l as pcm16, u as samples16, f as scheduled, g as shown };
