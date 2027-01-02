vllm serve hf/muse-nv4 --host 127.0.0.1 --port 8000 --max-model-len 4096 --max-num-seqs 256 --gpu-memory-utilization 0.92 --kernel-config {"linear_backend_per_quant":{"nvfp4_w4a16":"humming"}}
