# erros de alocacao/liberacao e coalescencia
alloc 5 first
init 20
alloc 8 first
alloc 8 first
freeid 1
# sem espaco contiguo: livre total 12, maior buraco 8
alloc 10 first
# id que nao existe
freeid 9
# endereco que nao e inicio de bloco alocado
freeaddr 3
freeaddr 16
# libera o id 2 pelo endereco: os tres pedacos viram um buraco so
freeaddr 8
show
