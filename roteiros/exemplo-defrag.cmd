# defrag, erro de alocacao e coalescencia
init 64
alloc 10 first
alloc 8 first
alloc 6 first
freeid 2
# OPT: so o id=3 precisa mudar de lugar
defrag opt
alloc 20 best
# erro: nao cabe 40 bytes
alloc 40 worst
freeaddr 0
# INIT: o espaco livre vai para o inicio
defrag init
