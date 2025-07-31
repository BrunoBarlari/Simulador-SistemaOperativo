for port in 8001 8002 8003 8004; do
  pid=$(lsof -ti :$port)
  if [ -n "$pid" ]; then
    echo "Matando proceso en puerto $port (PID: $pid)"
    sudo kill -9 $pid
  else
    echo "No hay proceso en el puerto $port"
  fi
done
