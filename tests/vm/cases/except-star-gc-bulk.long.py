# Heavy allocation pressure across ExceptionGroup.split and except* without --gc-stress.
import gc
def cond(e):
    junk=[str(i)*3 for i in range(3000)]
    return isinstance(e,ValueError)
for r in range(60):
    g=ExceptionGroup("g%d"%r,[ExceptionGroup("n%d_%d"%(r,k),[ValueError("v%d"%k),TypeError("t%d"%k)]) for k in range(12)])
    m,rest=g.split(cond)
    assert [str(x.exceptions[0]) for x in m.exceptions]==["v%d"%k for k in range(12)], m
    assert [x.message for x in rest.exceptions]==["n%d_%d"%(r,k) for k in range(12)], rest
    try:
        try: raise g
        except* ValueError as e:
            junk=[str(i)*3 for i in range(3000)]; raise
        except* TypeError as e:
            junk=[str(i)*3 for i in range(3000)]; raise KeyError(r)
    except BaseExceptionGroup as e: assert len(e.exceptions)==2, e
print("ok")
