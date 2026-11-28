# compara first, best e worst fit no mesmo cenario
# buracos: @10 +5, @25 +3 e @48 +16
init 64
alloc 10 first
alloc 5 first
alloc 10 first
alloc 3 first
alloc 20 first
freeid 2
freeid 4
show
# first fit: vai para @10 (primeiro buraco que cabe)
alloc 3 first
show
# best fit: vai para @25 (menor buraco que cabe)
alloc 3 best
show
# worst fit: vai para @48 (maior buraco)
alloc 3 worst
show
