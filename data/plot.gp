set term pngcairo size 1200,800 enhanced font 'Verdana,10'
set output 'data/distribution_comparison.png'
set title 'Comparison of Random Number Generators: rand() vs lrand48()'
set xlabel 'Bucket Index (Normalized)'
set ylabel 'Frequency'
set grid
set style data lines
plot 'data/results.dat' using 1:2 title 'Client (rand)' with lines lw 2 lc rgb 'red', \
     'data/results.dat' using 1:3 title 'Server (lrand48)' with lines lw 2 lc rgb 'blue'
