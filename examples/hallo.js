// JavaScript (Rhino) für JAmiga: java -cp Programs/js-1.5R4.1.jar org.mozilla.javascript.tools.shell.Main Programs/hallo.js
print("Hallo aus Rhino " + version());
function fib(n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }
var s = [];
for (var i = 0; i < 15; i++) s.push(fib(i));
print("Fibonacci: " + s.join(", "));
var o = { name: "Amiga", jahr: 1985 };
print(o.name + " gibt es seit " + o.jahr + ", also " + (2026 - o.jahr) + " Jahre");
var liste = new java.util.TreeSet();
liste.add("Workbench"); liste.add("Intuition"); liste.add("Exec");
print("Java-TreeSet: " + liste);
