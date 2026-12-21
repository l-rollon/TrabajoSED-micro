# TrabajoSED-micro
## Objetivo del Proyecto

El objetivo de este proyecto es desarrollar un juego electrónico en el que el usuario deberá adivinar una combinación secreta de un cerrojo formada por cuatro dígitos. Cada uno de estos dígitos se insertarán por medio de unos potenciómetros.

El usuario deberá introducir una combinación que considere correcta. A continuación, el sistema analizará los valores introducidos y proporcionará información sobre la proximidad de estos respecto a la combinación secreta, indicando si el resultado es «frío» o «caliente». De esta manera, el usuario podrá ajustar sus intentos hasta conseguir descubrir la combinación correcta y abrir el cerrojo.

## Funcionamiento del juego

El funcionamiento del proyecto se controlará mediante una máquina de estados finitos de tipo Moore. Por tanto, las salidas del sistema dependerán exclusivamente del estado actual en el que se encuentre la máquina.

La máquina estará formada por seis estados:

| ESTADO | NOMBRE DEL ESTADO | ACCIÓN DEL ESTADO |
| :--- | :--- | :--- |
| S0 | APAGADO | "El juego está apagado. El cerrojo permanece cerrado y espera a que se encienda." |
| S1 | INICIO | "Espera a que el usuario introduzca los dígitos con los potenciómetros. El valor del código secreto es asignado con estos valores. Una vez seleccionado 'OK', guarda estos valores y pasa a S2" |
| S2 | PREPARADO | "Espera a que el usuario introduzca los valores que cree que son los del código secreto. Una vez seleccionado 'OK', la máquina guarda los valores y pasa a S3" |
| S3 | COMPROBACIÓN | "Analiza cómo de lejos están los valores introducidos del código secreto. Según esto, si no son los correctos indica frío o caliente y vuelve a S2, si sí fueran los correctos pasaría a S4. El cambio al siguiente estado ocurre cuando se selecciona 'OK'. Si no quedan mas intentos vamos a S6" |
| S4 | ABRE | "Se abre el cerrojo." |
| S5 | CIERRE | "Cierra el cerrojo." |
| S6 | SIN INTENTOS | "Volvemos a inicio porque nos hemos quedado sin intentos" |

El funcionamiento de la máquina de estados estará determinado por las siguientes variables:

| VARIABLE(S) | FUNCIÓN |
| :--- | :--- |
| POWER | Encender o apagar la máquina. |
| pressOK | Determinar si el usuario ha seleccionado "OK". |
| D0, D1, D2, D3 | El valor del código secreto que introduce el usuario al comienzo del juego por medio de potenciómetros. |
| guessD0, guessD1, guessD2, guessD3 | El valor del intento de adivinación del código secreto por parte del usuario. |
| FlagLock1 | Abrir o cerrar el cerrojo. |
| FlagLock2 | Cuando el código es incorrecto te informa si te quedan más intentos (no sabemos si es necesario, necesitamos confirmacion) | 
| CurrentState | Determinar el estado actual de la máquina de estado. |

El sistema debe poder apagarse en cualquier estado. En caso de que el cerrojo esté abierto, este deberá de cerrarse antes de apagarse.

| ESTADO | ¿Se puede apagar? | Acción al pulsar POWER |
| :--- | :--- | :--- |
| S0 | No aplica/ ya está apagado | El juego se enciende. |
| S1 | Sí | El juego se apaga. |
| S2 | Sí | El juego se apaga. |
| S3 | Sí | El juego se apaga. |
| S4 | Sí | El juego pasa a S5 y después se apaga. |
| S5 | Es un estado pre-apagado | XXXXXXXXXXX |
