1. Definición del Protocolo de Comunicación:
* [ ] Identificar todos los tipos de mensajes que se enviarán entre módulos (incluso los más simples para este checkpoint, como un saludo/handshake inicial).
* [ ] Para cada tipo de mensaje, definir qué datos contendrá (Ej: tipo de mensaje, tamaño de los datos, datos específicos).
* [ ] Decidir un formato común para la cabecera de los mensajes (Ej: codigo_operacion + tamaño_payload).
* [ ] Documentar este protocolo para que todo el grupo lo entienda.

2. Implementación de Serialización/Deserialización:
* [ ] Crear funciones (o usar las de las commons si existen) para "empaquetar" (serializar) los datos de las estructuras C en un buffer de bytes listo para enviar.
* [ ] Crear funciones (o usar las de las commons) para "desempaquetar" (deserializar) un buffer de bytes recibido y reconstruir las estructuras C originales.
* [ ] Incluir manejo del codigo_operacion y tamaño_payload en estas funciones.

3. Implementación de Módulos Servidor:
* Kernel:
* [ ] Crear socket de escucha para conexiones de CPU (Dispatch) [source: 99].
* [ ] Crear socket de escucha para conexiones de CPU (Interrupt) [source: 99].
* [ ] Crear socket de escucha para conexiones de IO [source: 99].
* [ ] Implementar bind, listen en cada socket de escucha.
* [x] Implementar accept para aceptar nuevas conexiones (probablemente en hilos separados para no bloquear).
* Memoria:
* [x] Crear socket de escucha para conexiones de Kernel y CPU [source: 193].
* [x ] Implementar bind, listen en el socket de escucha.
* [x ] Implementar accept para aceptar nuevas conexiones (probablemente en hilos separados).

4. Implementación de Módulos Cliente:
* CPU:
* [ ] Implementar conexión al socket de Dispatch del Kernel [source: 153].
* [ ] Implementar conexión al socket de Interrupt del Kernel [source: 153].
* [ ] Implementar conexión al socket de Memoria [source: 153].
* [ ] Usar socket y connect para cada conexión.
* IO:
* [ ] Implementar conexión al socket de IO del Kernel [source: 108].
* [ ] Usar socket y connect.
* Kernel (como cliente de Memoria):
* [ ] Implementar la lógica para crear una conexión temporal a Memoria cuando sea necesario (para este checkpoint, solo establecerla y cerrarla podría ser suficiente) [source: 47].
* [ ] Usar socket y connect.

5. Manejo Básico de Conexiones:
* [ ] Enviar un mensaje de "handshake" o saludo inicial al establecer una conexión para verificarla (Ej: El IO envía su nombre al Kernel [source: 103]).
* [ ] Implementar la recepción básica de mensajes (recv) después de aceptar/conectar.
* [ ] Deserializar el mensaje recibido para interpretarlo (al menos el saludo inicial).
* [ ] Cerrar sockets correctamente (close o shutdown).

6. Integración con Configuración y Logs:
* [ ] Leer IPs y Puertos de los archivos de configuración (.config) de cada módulo usando las commons [source: 98, 108, 153, 193].
* [ ] Utilizar las funciones de log de las commons para registrar eventos clave:
* Inicio del servidor en un puerto.
* Intento de conexión a un servidor.
* Conexión establecida (cliente y servidor).
* Recepción de mensaje (al menos el tipo).
* Error en alguna operación de red.
* Conexión cerrada.

7. Manejo Básico de Errores:
* [ ] Verificar los valores de retorno de las funciones de socket (socket, bind, listen, accept, connect, send, recv).
* [ ] Loguear errores si ocurren.
* [ ] Decidir cómo manejar errores simples (Ej: si connect falla, reintentar o terminar?).

8. Pruebas:
* [ ] Compilar todos los módulos.
* [ ] Ejecutar los módulos servidor (Kernel, Memoria).
* [ ] Ejecutar los módulos cliente (CPU, IO).
* [ ] Verificar en los logs que todas las conexiones esperadas se establecen correctamente.
* [ ] Verificar que los mensajes de saludo/handshake se envían y reciben.
