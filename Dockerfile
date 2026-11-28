#linux pequeno com gcc e make
FROM alpine:3.20
RUN apk add --no-cache gcc musl-dev make
#pasta do projeto dentro do container
WORKDIR /app
#copia o projeto e compila
COPY . .
RUN make
#por padrao abre o simulador no modo interativo
CMD ["./simulador"]
