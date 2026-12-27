# A large array.array's iterator outside --gc-stress.
import array
big = array.array('i', range(100000))
print(sum(big))
