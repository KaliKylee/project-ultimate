# read a PyTorch .pth (zip) state dict without torch: returns {name: numpy array}
import os, zipfile, pickle, numpy as np, collections
def load(path):
    z = zipfile.ZipFile(path)
    prefix = z.namelist()[0].split('/')[0]
    dt = {'FloatStorage': np.float32, 'HalfStorage': np.float16, 'LongStorage': np.int64, 'IntStorage': np.int32}
    class U(pickle.Unpickler):
        def find_class(self, mod, name):
            if name == '_rebuild_tensor_v2':
                def rb(storage, offset, size, stride, *a):
                    arr = storage
                    if not size: return arr[offset:offset+1].reshape(())
                    st = [s * arr.itemsize for s in stride]
                    return np.lib.stride_tricks.as_strided(arr[offset:], shape=size, strides=st).copy()
                return rb
            if name in dt: return name
            if name == 'OrderedDict': return collections.OrderedDict
            if mod == 'torch._utils' and name == '_rebuild_parameter':
                return lambda data, rg, bh, *a: data
            return super().find_class(mod, name)
        def persistent_load(self, pid):
            _, stype, key, loc, n = pid
            raw = z.read('%s/data/%s' % (prefix, key))
            return np.frombuffer(raw, dtype=dt[stype if isinstance(stype, str) else stype.__name__]).copy()
    return U(z.open('%s/data.pkl' % prefix)).load()
