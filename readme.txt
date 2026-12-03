LECTORES Y ESCRITORES (TAREA 2 - SO)

Implementación en C++17 del problema de Lectores y Escritores para el curso de Sistemas Operativos. Incluye control mediante monitor con variables de condición (cond, políticas lectores, escritores y fifo), control atómico de 64 bits (atomic con política escritores), verificación de traza y scripts de benchmark con ThreadSanitizer.

INTEGRANTEs
-----------
- Javiera Aravena
- Felipe de la Fuente
- Maximiliano Guerrero
- Francisco Rubilar

REQUISITOS
----------
- g++ con soporte para C++17 y pthread
- make (opcional, también se compila directo con g++)

COMPILACIÓN
-----------
Desde la raíz del proyecto:
  make

Alternativa utilizada en scripts/bench.sh:
  g++ -std=c++17 -O2 -Wall -Wextra -pthread -Iinclude src/rw.cpp src/monitor_rw.cpp src/monitor_fifo.cpp src/verificador.cpp src/control_atomico_rw.cpp -o rw

EJECUCIÓN
---------
Sintaxis general:
  ./rw <modo> <politica> <L> <E> <K> <dur_lec_us> <dur_esc_us> [notraza]

Parámetros:
- <modo>: cond | atomic (atomic solo admite escritores)
- <politica>: lectores | escritores | fifo
- <L>, <E>, <K>: enteros >= 1, con L + E <= 1000
- <dur_lec_us>, <dur_esc_us>: duraciones en microsegundos (>= 0)
- [notraza]: opcional, desactiva el registro de traza

Ejemplos:
  ./rw cond lectores 8 1 200 1000 100
  ./rw cond escritores 2 6 100 500 200
  ./rw cond fifo 6 2 100 200 500
  ./rw atomic escritores 6 2 100 200 500
  ./rw cond escritores 8 8 10000 0 0 notraza
  ./rw atomic escritores 8 8 10000 0 0 notraza

RESULTADOS EXPERIMENTALES (E1, E2 Y THREADSANITIZER)
----------------------------------------------------
Desde la raíz del proyecto:
bash scripts/bench.sh all.

Genera en resultados/ los archivos e1_crudo.csv, e1_promedios.csv, e1_tabla.md, e2_crudo.csv, e2_promedios.csv, e2_tabla.md y tsan.log (junto con las corridas en resultados/crudo/).