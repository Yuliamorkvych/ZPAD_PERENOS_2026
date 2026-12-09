import sys; sys.path.insert(0, '.')
import matplotlib; matplotlib.use('Agg')
import numpy as np, harmonic_app as h
fig,w=h.build_app()
n1=w['update'] and h.make_noise(0,0.1).copy()
y_before=h.harmonic_with_noise(1,0.5,0,0,0.1)
w['s_amp'].set_val(2.0)   # change harmonic
n2=h.make_noise(0,0.1)
assert np.allclose(n1,n2), "noise changed on harmonic change"
y_after=h.harmonic_with_noise(2,0.5,0,0,0.1)
assert np.allclose(y_after-2*np.sin(2*np.pi*0.5*h.T), y_before-np.sin(2*np.pi*0.5*h.T))
w['s_ncov'].set_val(0.5)  # change noise only
assert np.allclose(h.harmonic(2,0.5,0), 2*np.sin(2*np.pi*0.5*h.T))
w['chk'].set_active(0)    # hide noise
assert not w['chk'].get_status()[0]
w['on_reset'](None)
assert w['s_amp'].val==1.0 and w['s_ncov'].val==0.1 and w['chk'].get_status()[0]
clean=h.harmonic(1,0.5,0); flt=h.lowpass_filter(h.harmonic_with_noise(1,0.5,0,0,0.1),1.5,4)
print("RMSE filtered:",np.sqrt(np.mean((flt-clean)**2)), "noise std:", np.sqrt(0.1))
print('Усі перевірки пройдено')
