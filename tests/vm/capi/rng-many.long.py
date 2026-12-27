# Longer MT19937 draw sequence outside --gc-stress.
import random
random.seed(1234)
total = 0
for i in range(10000):
    total += random.randrange(1000)
print(total)
