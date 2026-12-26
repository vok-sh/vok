a = [0, 1, 2, 3, 4]
a[:] = a[2:] + a[:2]
print(a)
b = [0, 1, 2, 3, 4]
b[1:4] = b[3:4] + b[1:3]
print(b)

class Holder:
    def __getitem__(self, index):
        return [8, 9]
    def __setitem__(self, index, values):
        print("holder:", values)

h = Holder()
h[:] = h[1:] + h[:1]

c = [0, 1, 2, 3, 4, 5]
del c[::2]
print(c)
d = [0, 1, 2, 3, 4, 5]
del d[4:0:-2]
print(d)
try:
    del d[::0]
except ValueError:
    print("zero-step")

big = list(range(200000))
del big[::2]
print(len(big), big[0], big[-1])
big2 = list(range(200000))
del big2[199999:0:-2]
print(len(big2), big2[0], big2[1], big2[-1])

