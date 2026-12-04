#!/bin/sh
#reserva 800 huge pages de 2 MB (mesmo comando da aula)
sudo sysctl -w vm.nr_hugepages=800
#mostra quantas foram reservadas (HugePages_Total e HugePages_Free)
cat /proc/meminfo | grep Huge
