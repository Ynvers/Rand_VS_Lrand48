set term pngcairo size 1200,800 enhanced font 'Verdana,10'
set output 'data/distribution_comparison.png'
set title 'Comparaison des générateurs : rand() vs lrand48()'
set xlabel 'Nombre généré (0 à RANGE_MAX-1)'
set ylabel 'Fréquence'
set grid
set style data lines
plot 'data/results.dat' using 1:2 title 'Client (rand)' with lines lw 2 lc rgb 'red', \
     'data/results.dat' using 1:3 title 'Serveur (lrand48)' with lines lw 2 lc rgb 'blue'
