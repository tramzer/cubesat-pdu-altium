"""Worst-case voltage at the output connector. Values in volts unless noted."""
from itertools import product

def limits(target, rtop, rbottom):
    # 0.05% initial resistor error and 10 ppm/degree C over 35 degrees from trim.
    err=0.0005+35*10e-6
    endpoints=[]
    for ref,rt,rb,ib in product((.591,.609),(rtop*(1-err),rtop*(1+err)),
                                (rbottom*(1-err),rbottom*(1+err)),(-50e-9,50e-9)):
        endpoints.append(ref*(1+rt/rb)+ib*rt)
    # Explicit validation allocations. The line/load and ripple entries require measurement.
    allowance=target*(.0005+.0005+.0019)
    lo,hi=min(endpoints)-allowance,max(endpoints)+allowance
    return min(endpoints),max(endpoints),lo,hi,100*(lo/target-1),100*(hi/target-1)

if __name__=="__main__":
    for target,top,bottom in [(5,22000,3000),(3.3,27000,6000)]:
        static_lo,static_hi,lo,hi,pct_lo,pct_hi=limits(target,top,bottom)
        print(f"{target:g} V  component corners {static_lo:.5f}..{static_hi:.5f} V; "
              f"with allowances {lo:.5f}..{hi:.5f} V ({pct_lo:+.3f}% / {pct_hi:+.3f}%)")
        assert lo>=target*.98 and hi<=target*1.02
