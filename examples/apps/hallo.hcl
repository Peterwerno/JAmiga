proc quadrat {x} { return [* $x $x] }
puts "Hallo aus Hecl!"
foreach i {1 2 3 4 5} { puts "$i zum Quadrat ist [quadrat $i]" }
