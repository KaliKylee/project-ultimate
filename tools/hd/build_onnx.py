# realesr-general-x4v3 (SRVGGNetCompact) as an ONNX graph, from its weights
import sys, numpy as np, onnx
from onnx import helper, TensorProto, numpy_helper
sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__)))
import loadpth
HERE = __import__('os').path.dirname(__import__('os').path.abspath(__file__))
p = loadpth.load(__import__('os').path.join(HERE, 'realesr-general-x4v3.pth'))['params']
nodes, inits = [], []
def W(name, arr):
    inits.append(numpy_helper.from_array(arr.astype(np.float32), name)); return name
x = 'input'; i = 0; n = 0
while 'body.%d.weight' % i in p:
    w = p['body.%d.weight' % i]
    if w.ndim == 4:
        out = 'c%d' % n
        nodes.append(helper.make_node('Conv', [x, W('w%d' % i, w), W('b%d' % i, p['body.%d.bias' % i])], [out], pads=[1, 1, 1, 1], kernel_shape=[3, 3]))
    else:
        out = 'a%d' % n
        nodes.append(helper.make_node('PRelu', [x, W('s%d' % i, w.reshape(-1, 1, 1))], [out]))
    x = out; i += 1; n += 1
nodes.append(helper.make_node('DepthToSpace', [x], ['up'], blocksize=4, mode='CRD'))
nodes.append(helper.make_node('Resize', ['input', '', W('scales', np.array([1, 1, 4, 4], np.float32))], ['base'], mode='nearest'))
nodes.append(helper.make_node('Add', ['up', 'base'], ['output']))
g = helper.make_graph(nodes, 'srvgg', [helper.make_tensor_value_info('input', TensorProto.FLOAT, [1, 3, None, None])],
                      [helper.make_tensor_value_info('output', TensorProto.FLOAT, [1, 3, None, None])], inits)
m = helper.make_model(g, opset_imports=[helper.make_opsetid('', 13)])
m.ir_version = 8
onnx.checker.check_model(m)
onnx.save(m, __import__('os').path.join(HERE, 'srvgg_x4.onnx'))
print('ok', len(nodes))
