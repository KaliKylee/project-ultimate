# x4 upscale with Real-ESRGAN realesr-general-x4v3 (SRVGGNetCompact, BSD-3) on ONNX Runtime.
# srvgg_x4.onnx is built from realesr-general-x4v3.pth by build_onnx.py (no PyTorch needed).
import os, subprocess, sys
import numpy as np, onnxruntime as ort
HERE = os.path.dirname(os.path.abspath(__file__))
_sess = None
def sess():
    global _sess
    if _sess is None:
        model = os.path.join(HERE, 'srvgg_x4.onnx')
        if not os.path.exists(model):
            subprocess.check_call([sys.executable, os.path.join(HERE, 'build_onnx.py')], cwd=HERE)
        o = ort.SessionOptions(); o.intra_op_num_threads = 2
        _sess = ort.InferenceSession(model, o, providers=['CPUExecutionProvider'])
    return _sess
def up4(rgb):
    """rgb: HxWx3 uint8 -> 4H x 4W x 3 uint8. Edges wrap (textures repeat)."""
    h, w = rgb.shape[:2]
    pad = 8
    x = np.pad(rgb, ((pad, pad), (pad, pad), (0, 0)), mode='wrap').astype(np.float32) / 255.0
    y = sess().run(None, {'input': x.transpose(2, 0, 1)[None]})[0][0]
    y = y.transpose(1, 2, 0)[pad * 4: pad * 4 + h * 4, pad * 4: pad * 4 + w * 4]
    return np.clip(y * 255.0 + 0.5, 0, 255).astype(np.uint8)
