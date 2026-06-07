# Procedimiento de Implementación

## Paso 1 - Conexión del Hardware

Se conectó un módulo CP2102 a una protoboard utilizando un botón y un LED.

### Conexión

```text
TXD ---- Botón ---- RXD
                  |
                  +---- Resistencia ---- LED ---- GND
```

---

## Paso 2 - Verificar detección del CP2102

Conectar el CP2102 al equipo Ubuntu.

Verificar que Linux detecta el dispositivo:

```bash
ls /dev/ttyUSB*
```

Resultado esperado:

```text
/dev/ttyUSB0
```

---

## Paso 3 - Instalar dependencias

Actualizar repositorios:

```bash
sudo apt update
```

Instalar herramientas necesarias:

```bash
sudo apt install python3-serial
sudo apt install build-essential
sudo apt install linux-headers-$(uname -r)
```

---

## Paso 4 - Crear programa de prueba

Crear archivo:

```bash
nano test_cp2102.py
```

import serial
import time

try:
    ser = serial.Serial('/dev/ttyUSB0', 9600, timeout=0.5)

    print("CP2102 conectado")
    print("Presiona Ctrl+C para salir")

    while True:

        ser.reset_input_buffer()

        ser.write(b'A')

        data = ser.read(1)

        if data == b'A':
            print("BOTON PRESIONADO - LED ENCENDIDO")
        else:
            print("BOTON SUELTO - LED APAGADO")

        time.sleep(0.5)

except KeyboardInterrupt:
    print("\nPrograma finalizado")

except Exception as e:
    print("Error:", e)

#Guardar el código de prueba.

Ejecutar:

```bash
python3 test_cp2102.py
```

Salida esperada:

```text
BOTON PRESIONADO - LED ENCENDIDO
BOTON SUELTO - LED APAGADO
```

---

## Paso 5 - Crear carpeta del proyecto

```bash
mkdir ~/cp2102_kernel
cd ~/cp2102_kernel
```

---

## Paso 6 - Crear monitor serial

Crear archivo:

```bash
nano monitor.py
```
import serial
import time

s = serial.Serial('/dev/ttyUSB0', 9600, timeout=0.2)

print("Monitor iniciado")

while True:
    s.reset_input_buffer()

    s.write(b'A')
    data = s.read(1)

    with open("/tmp/button_state", "w") as f:
        if data == b'A':
            f.write("button led\n")
            print("BUTTON LED")
        else:
            f.write("")
            print("VACIO")

    time.sleep(0.5)

---
Guardar el código encargado de:

- Leer `/dev/ttyUSB0`
- Detectar el botón
- Actualizar `/tmp/button_state`

Ejecutar:

```bash
python3 monitor.py
```

---

## Paso 7 - Verificar actualización del estado

Abrir otra terminal: y ejecutando python3 monitor.py

```bash
cat /tmp/button_state
```

Resultados:

Botón presionado:

```text
button led
```

Botón liberado:

```text
(vacío)
```

---

## Paso 8 - Crear módulo Kernel

Crear archivo:

```bash
nano cp2102_button.c
```

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/uaccess.h>
#include <linux/file.h>

#define DEVICE_NAME "cp2102_button"

static ssize_t dev_read(struct file *file,
                        char __user *buf,
                        size_t len,
                        loff_t *offset)
{
    struct file *fp;
    char kbuf[64];
    loff_t pos = 0;
    ssize_t bytes;

    if (*offset > 0)
        return 0;

    fp = filp_open("/tmp/button_state", O_RDONLY, 0);

    if (IS_ERR(fp))
        return 0;

    memset(kbuf, 0, sizeof(kbuf));

    bytes = kernel_read(fp, kbuf, sizeof(kbuf) - 1, &pos);

    filp_close(fp, NULL);

    if (bytes <= 0)
        return 0;

    if (copy_to_user(buf, kbuf, bytes))
        return -EFAULT;

    *offset = bytes;

    return bytes;
}

static const struct file_operations fops = {
    .owner = THIS_MODULE,
    .read = dev_read,
};

static struct miscdevice mydev = {
    .minor = MISC_DYNAMIC_MINOR,
    .name = DEVICE_NAME,
    .fops = &fops,
    .mode = 0666
};

static int __init my_init(void)
{
    printk(KERN_INFO "cp2102_button cargado\n");
    return misc_register(&mydev);
}

static void __exit my_exit(void)
{
    misc_deregister(&mydev);
    printk(KERN_INFO "cp2102_button descargado\n");
}

module_init(my_init);
module_exit(my_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Cinthia Robles");
MODULE_DESCRIPTION("Modulo Kernel CP2102 Button LED");
MODULE_VERSION("1.0");

---


Guardar el código del módulo.

---

## Paso 9 - Crear Makefile

Crear archivo:

```bash
nano Makefile
```

Contenido:

```make
obj-m += cp2102_button.o

all:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules

clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean
```

---


## Paso 10 - Compilar módulo

```bash
make clean
make
```

cargar modulo

Archivos generados:

```text
cp2102_button.ko
cp2102_button.o
cp2102_button.mod.c
```

---

## Paso 11 - Cargar módulo

```bash
sudo insmod cp2102_button.ko
```

Verificar:

```bash
lsmod | grep cp2102
```

Resultado:

```text
cp2102_button
```

---

## Paso 12 - Verificar dispositivo creado

```bash
ls -l /dev/cp2102_button
```

Resultado:

```text
crw-rw-rw-
```

---

## Paso 13 - Pruebas finales

Terminal 1:

```bash
python3 monitor.py
```

Terminal 2:

```bash
cat /tmp/button_state
```

Terminal 3:

```bash
cat /dev/cp2102_button
```

---

# Evidencias

## Detección del CP2102

```bash
ls /dev/ttyUSB*
```

## Estado del botón

```bash
cat /tmp/button_state
```

## Dispositivo Kernel

```bash
cat /dev/cp2102_button
```

---

# Estructura del Proyecto

```text
cp2102_kernel/
│
├── cp2102_button.c
├── monitor.py
├── Makefile
├── README.md
└── docs/
    └── conexion.jpg
```


# Problemas Encontrados y Soluciones

Durante el desarrollo del proyecto se presentaron diversos inconvenientes técnicos relacionados con el hardware, el sistema operativo y el desarrollo del módulo del kernel.

---

## 1. Secure Boot impedía cargar módulos del kernel

### Problema

Al intentar cargar el módulo utilizando:

```bash
sudo insmod cp2102_button.ko
```

se obtenía el error:

```text
Key was rejected by service
```

### Causa

Ubuntu detectó que el equipo tenía Secure Boot habilitado, lo que impide cargar módulos no firmados.

### Solución

Se ingresó al BIOS/UEFI del equipo y se deshabilitó Secure Boot.

Posteriormente el módulo pudo cargarse correctamente.

---

## 2. Ubuntu Live no conservaba los archivos

### Problema

Al reiniciar el sistema se perdían todos los archivos creados.

### Causa

Se utilizó Ubuntu en modo Live USB sin almacenamiento persistente.

### Solución

Se documentó cada paso del proyecto para poder reconstruir rápidamente el entorno de trabajo después de cada reinicio.

---

## 3. El CP2102 no era detectado inicialmente

### Problema

No aparecía el dispositivo serial.

### Verificación

```bash
ls /dev/ttyUSB*
```

### Solución

Se verificó la conexión USB y la correcta carga del controlador CP210x proporcionado por Linux.

---

## 4. Problemas al acceder directamente al CP2102 desde el módulo del kernel

### Problema

Se intentó controlar el dispositivo USB directamente desde el módulo mediante funciones USB del kernel.

Durante las pruebas aparecieron errores y bloqueos reportados por:

```bash
sudo dmesg
```

### Causa

La comunicación USB a bajo nivel requiere una implementación más compleja y dependiente del controlador del dispositivo.

### Solución

Se decidió utilizar el controlador oficial CP210x de Linux y acceder al dispositivo serial mediante:

```text
/dev/ttyUSB0
```

---

## 5. El módulo no reflejaba el estado correcto del botón

### Problema

El archivo:

```text
/dev/cp2102_button
```

mostraba información que no coincidía con el estado físico del botón.

### Solución

Se implementó una aplicación de usuario (`monitor.py`) encargada de actualizar el archivo:

```text
/tmp/button_state
```

Posteriormente el módulo utilizó esta información para exponer el estado del dispositivo.

---

## 6. Errores de sintaxis en Python

### Problema

Al ejecutar:

```bash
python3 monitor.py
```

apareció el error:

```text
SyntaxError
```

### Causa

Parte del código fuente del módulo kernel fue copiado accidentalmente dentro del archivo Python.

### Solución

Se recreó el archivo `monitor.py` con el código correcto y se verificó nuevamente su ejecución.

---

## 7. Dificultad para depurar la comunicación serial

### Problema

Inicialmente no era posible determinar si el error provenía del hardware, del programa Python o del módulo del kernel.

### Solución

Se desarrolló una aplicación independiente:

```text
test_cp2102.py
```

que permitió validar:

- Comunicación serial.
- Funcionamiento del botón.
- Funcionamiento del LED.
- Recepción de datos.

Una vez validado el hardware se continuó con el desarrollo del módulo.

---

# Lecciones Aprendidas

Durante el proyecto se adquirieron conocimientos sobre:

- Desarrollo de módulos del kernel Linux.
- Creación de dispositivos en `/dev`.
- Comunicación serial mediante CP2102.
- Interacción entre espacio de usuario y espacio kernel.
- Compilación de módulos utilizando Makefiles.
- Diagnóstico de errores mediante `dmesg`.
- Administración de dispositivos Linux.

El proyecto permitió comprender la interacción entre hardware, sistema operativo y aplicaciones de usuario dentro de una arquitectura Linux.
