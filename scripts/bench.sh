set -u
cd "$(dirname "$0")/.."

REPS=${REPS:-5}
OUT=resultados
mkdir -p "$OUT/crudo"

# VARIANTES: "modo politica"
VARIANTES_E1=("cond lectores" "cond escritores" "cond fifo" "atomic escritores")
VARIANTES_E2=("cond escritores" "atomic escritores")

# CONFIGURACIONES E1:  "nombre L E K dur_lec_us dur_esc_us"
CONFIG_E1=(
  "cfg1  1 1 20  500  500"
  "cfg2  6 2 100 200  500"
  "cfg3  2 6 100 500  200"
  "cfg4  8 8 100 0    0"
  "cfg5  8 1 200 1000 100"
)

# CONFIGURACIONES E2: las mismas de E1, pero la sin pausas (cfg4) usa K = 10000
# (se ejecutan siempre con notraza)
CONFIG_E2=(
  "cfg1  1 1 20    500  500"
  "cfg2  6 2 100   200  500"
  "cfg3  2 6 100   500  200"
  "cfg4  8 8 10000 0    0"
  "cfg5  8 1 200   1000 100"
)

# compilacion
FUENTES="src/rw.cpp src/monitor_rw.cpp src/monitor_fifo.cpp src/verificador.cpp src/control_atomico_rw.cpp"
FLAGS="-std=c++17 -O2 -Wall -Wextra -pthread -Iinclude"

compilar() {
  echo ">> Compilando rw ..."
  g++ $FLAGS $FUENTES -o rw || { echo "ERROR: no compila rw"; exit 1; }
}

# extrae un campo "clave=valor" de la salida 
campo() { # $1 = archivo, $2 = regex de la clave 
  grep -o "$2=[^ ]*" "$1" | head -1 | cut -d= -f2
}
# promedio/maximo de espera: linea "espera_lectoras_us: prom=X max=Y"
espera() { # $1 archivo, $2 lectoras|escritoras, $3 prom|max
  grep "^espera_$2_us" "$1" | grep -o "$3=[^ ]*" | cut -d= -f2
}

CAB="variante,config,rep,L,E,K,pared_ms,cpu_ms,lec_prom_us,lec_max_us,esc_prom_us,esc_max_us,max_lectoras,correcto,politica_ok,evidencia,f_ocupado,f_esc_esperando,f_cas"

correr_conjunto() { 
  local nombre="$1" extra="$2"; shift 2
  local csv="$OUT/${nombre}_crudo.csv"
  echo "$CAB" > "$csv"
  for linea in "${VARIANTES[@]}"; do
    set -- $linea; local modo="$1" pol="$2"
    for cfg in "${CONFIGS[@]}"; do
      set -- $cfg; local cn="$1" L="$2" E="$3" K="$4" dl="$5" de="$6"
      for rep in $(seq 1 $REPS); do
        local f="$OUT/crudo/${nombre}_${modo}_${pol}_${cn}_r${rep}.txt"
        ./rw "$modo" "$pol" "$L" "$E" "$K" "$dl" "$de" $extra > "$f" 2>&1
        local po="NA" ev="NA" fo="NA" fe="NA" fc="NA"
        if [ "$modo" = "cond" ] && [ -z "$extra" ]; then
          po=$(campo "$f" politica_ok); ev=$(campo "$f" evidencia)
        fi
        if [ "$modo" = "atomic" ]; then
          fo=$(campo "$f" recurso_ocupado); fe=$(campo "$f" escritoras_esperando); fc=$(campo "$f" cas_fallido)
        fi
        echo "${modo}-${pol},${cn},${rep},${L},${E},${K},$(campo "$f" tiempo_pared_ms),$(campo "$f" tiempo_cpu_ms),$(espera "$f" lectoras prom),$(espera "$f" lectoras max),$(espera "$f" escritoras prom),$(espera "$f" escritoras max),$(campo "$f" max_lectoras_simultaneas),$(campo "$f" correcto),${po},${ev},${fo},${fe},${fc}" >> "$csv"
        echo "[$nombre] $modo $pol $cn rep $rep -> correcto=$(campo "$f" correcto)"
      done
    done
  done
  promediar "$csv" "$OUT/${nombre}_promedios.csv" "$OUT/${nombre}_tabla.md"
}

# promedios por (variante, config) + tabla Markdown
promediar() { 
  awk -F, -v OFS=, 'NR>1 {
      k=$1 "," $2; n[k]++;
      for(i=7;i<=13;i++) s[k,i]+=$i;
      if($14!="SI") mal[k]++;
      if($15=="NO") polmal[k]++;
      if($17!="NA"){ for(i=17;i<=19;i++) s[k,i]+=$i }
      if($16!="NA") s[k,16]+=$16;
      if(!(k in orden)) { orden[k]=++c; lista[c]=k }
    }
    END {
      print "variante,config,reps,pared_ms,cpu_ms,lec_prom_us,lec_max_us,esc_prom_us,esc_max_us,max_lectoras,correctas,politica_ok_fallas,evidencia_prom,f_ocupado_prom,f_esc_esp_prom,f_cas_prom";
      for(j=1;j<=c;j++){ k=lista[j]; m=n[k];
        printf "%s,%d", k, m;
        for(i=7;i<=13;i++) printf ",%.3f", s[k,i]/m;
        printf ",%d/%d,%d", m-mal[k], m, polmal[k]+0;
        printf ",%.1f,%.1f,%.1f,%.1f\n", s[k,16]/m, s[k,17]/m, s[k,18]/m, s[k,19]/m;
      }
    }' "$1" > "$2"
  {
    echo "| variante | config | pared (ms) | CPU (ms) | espera lec prom/max (us) | espera esc prom/max (us) | max lectoras | correctas | politica_ok fallas | evidencia prom | fallos ocupado/esc_esp/cas |"
    echo "|---|---|---|---|---|---|---|---|---|---|---|"
    awk -F, 'NR>1 {printf "| %s | %s | %.2f | %.2f | %.1f / %.1f | %.1f / %.1f | %.1f | %s | %s | %.1f | %.1f / %.1f / %.1f |\n",$1,$2,$4,$5,$6,$7,$8,$9,$10,$11,$12,$13,$14,$15,$16}' "$2"
  } > "$3"
  echo ">> Promedios: $2   Tabla: $3"
}

hacer_e1() { CONFIGS=("${CONFIG_E1[@]}"); VARIANTES=("${VARIANTES_E1[@]}"); correr_conjunto e1 ""; }
hacer_e2() { CONFIGS=("${CONFIG_E2[@]}"); VARIANTES=("${VARIANTES_E2[@]}"); correr_conjunto e2 "notraza"; }

# ThreadSanitizer
hacer_tsan() {
  echo ">> Compilando con -fsanitize=thread ..."
  g++ -std=c++17 -O1 -g -Wall -Wextra -pthread -fsanitize=thread -Iinclude $FUENTES -o rw_tsan \
    || { echo "ERROR: no compila rw_tsan"; exit 1; }
  local log="$OUT/tsan.log"; : > "$log"
  local fallos=0
  for linea in "${VARIANTES_E1[@]}"; do
    set -- $linea; local modo="$1" pol="$2"
    for args in "4 4 200 50 50" "8 2 100 0 0" "2 8 100 20 20"; do
      echo "=== tsan $modo $pol $args" >> "$log"
      ./rw_tsan "$modo" "$pol" $args >> "$log" 2>&1
      rc=$?
      if grep -q "WARNING: ThreadSanitizer" "$log" || [ $rc -ne 0 ]; then
        echo "   TSan/ejecucion con problemas en: $modo $pol $args (rc=$rc)"; fallos=$((fallos+1))
      fi
    done
  done
  if [ $fallos -eq 0 ]; then echo ">> TSan: sin advertencias (log en $log)"; else echo ">> TSan: $fallos corridas con problemas, ver $log"; fi
  echo "(Recordatorio: ausencia de alertas no es prueba formal de correccion.)"
}

case "${1:-all}" in
  e1)   compilar; hacer_e1 ;;
  e2)   compilar; hacer_e2 ;;
  tsan) hacer_tsan ;;
  all)  compilar; hacer_e1; hacer_e2; hacer_tsan ;;
  *)    echo "Uso: $0 {e1|e2|tsan|all}"; exit 1 ;;
esac