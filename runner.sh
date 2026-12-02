#!/bin/bash
set -e

# Uso: ./runner.sh [Debug|Release|RelWithDebInfo]   (por defecto: Debug)
# Acepta mayusculas o minusculas (release, RELEASE, ...).
case "${1,,}" in
  ""|debug)       CONFIG="Debug" ;;
  release)        CONFIG="Release" ;;
  relwithdebinfo) CONFIG="RelWithDebInfo" ;;
  *)
    echo "Configuracion desconocida: '$1'"
    echo "Uso: $0 [Debug|Release|RelWithDebInfo]   (por defecto: Debug)"
    exit 1
    ;;
esac

LOGFILE="logs/run_${CONFIG}_$(date +%Y%m%d_%H%M%S).log"
mkdir -p logs
exec > >(tee -a "$LOGFILE") 2>&1
echo "Log guardado en: $LOGFILE"

if [ ! -d "build" ]; then
  echo "No existe la carpeta build/, generando el proyecto con CMake..."
  mkdir -p build
  cd build
  cmake -G "Ninja Multi-Config" ..
  cd ..
fi

echo "Compilando Project_AK ($CONFIG) ..."
cmake --build build --config "$CONFIG" --target Project_AK -- -j 8
echo "Compilacion terminada! "

# En Windows (MSVC/Ninja) el binario sale con extension .exe; en Linux/Mac, sin ella.
# Nota: el leak de SDL3/Wayland esta suprimido dentro del binario (main.cpp,
# __lsan_default_suppressions + __asan_default_options), no hace falta
# exportar ASAN_OPTIONS/LSAN_OPTIONS aqui. Solo Debug lleva ASan/UBSan.

EXE="build/$CONFIG/Project_AK"
if [ -f "build/$CONFIG/Project_AK.exe" ]; then
  EXE="build/$CONFIG/Project_AK.exe"
fi

echo "Ejecucion en proceso ($CONFIG) :)"
echo "| ------------------------------------------------------------------------------------------------ |"
"$EXE" || echo "El programa terminó con error (código $?)"
echo "| ------------------------------------------------------------------------------------------------ |"
