import gc
def cond(e):
    gc.collect()
    junk=[str(i)*3 for i in range(30)]
    return isinstance(e,ValueError)
for r in range(6):
    g=ExceptionGroup("g%d"%r,[ExceptionGroup("n%d_%d"%(r,k),[ValueError("v%d"%k),TypeError("t%d"%k)]) for k in range(4)])
    m,rest=g.split(cond)
    assert [str(x.exceptions[0]) for x in m.exceptions]==["v%d"%k for k in range(4)], m
    assert [x.message for x in rest.exceptions]==["n%d_%d"%(r,k) for k in range(4)], rest
    try:
        try: raise g
        except* ValueError as e:
            gc.collect(); junk=[str(i)*3 for i in range(30)]; raise
        except* TypeError as e:
            gc.collect(); junk=[str(i)*3 for i in range(30)]; raise KeyError(r)
    except BaseExceptionGroup as e: assert len(e.exceptions)==2, e
print("ok")
