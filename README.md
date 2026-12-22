# TrabajoSED-micro
## Objetivo del Proyecto

El objetivo de este proyecto es desarrollar un juego electrónico en el que el usuario deberá adivinar una combinación secreta de un cerrojo formada por cuatro dígitos. Cada uno de estos dígitos se insertarán por medio de unos potenciómetros.

El usuario deberá introducir una combinación que considere correcta. A continuación, el sistema analizará los valores introducidos y proporcionará información sobre la proximidad de estos respecto a la combinación secreta, indicando si el resultado es «frío» o «caliente». De esta manera, el usuario podrá ajustar sus intentos hasta conseguir descubrir la combinación correcta y abrir el cerrojo.

## Funcionamiento del juego

El funcionamiento del proyecto se controlará mediante una máquina de estados finitos de tipo Moore. Por tanto, las salidas del sistema dependerán exclusivamente del estado actual en el que se encuentre la máquina.

La máquina estará formada por seis estados:

| ESTADO | NOMBRE DEL ESTADO | ACCIÓN DEL ESTADO |
| :--- | :--- | :--- |
| S0 | S0_APAGADO |	Apagado (LED_ON apagado, FlagLock1 = 0). Espera POWER (PB1) para pasar a S1_INICIO.
| S1 | S1_INICIO | Parpadeo de LED_ON (PD13, 250 ms). Con OK (PA0) lee D[4] por ADC1, fija intentos = MAX_INTENTOS (5) y pasa a S2_PREPARADO.
| S2 | S2_PREPARADO |	LED_ON fijo. Con OK lee guessD[4], decrementa intentos y calcula Distancia().
| S3a |	S3_CALIENTE	| LED_CALIENTE (PD14) encendido (Distancia() <= UMBRAL_CALIENTE y > 0). Con OK vuelve a S2_PREPARADO si intentos > 0, si no a S6_SIN_INTENTOS.
| S3b |	S3_FRIO |	LED_FRIO (PD15) encendido (Distancia() > UMBRAL_CALIENTE). Con OK vuelve a S2_PREPARADO si intentos > 0, si no a S6_SIN_INTENTOS.
| S3c	| S3_CORRECTO |	LED_CALIENTE y LED_FRIO encendidos (Distancia() == 0). Con OK pasa a S4_ABRE.
| S4 |	S4_ABRE |	Cerrojo abierto (FlagLock1 = 1, LED_ABIERTO PD12 encendido). Con POWER pasa a S5_CIERRE e inicia tCierre.
| S5 |	S5_CIERRE | Cierre temporizado (FlagLock1 = 1, LED_ABIERTO parpadeando). Tras TIEMPO_CIERRE_MS (2000 ms) vuelve a S0_APAGADO; ignora POWER.
| S6 |	S6_SIN_INTENTOS |	LED_CALIENTE y LED_FRIO parpadeando (intentos == 0). Con OK reinicia en S1_INICIO.

El funcionamiento de la máquina de estados estará determinado por las siguientes variables:

| VARIABLE(S) | TIPO EN EL CODIGO | FUNCIÓN |
| :--- | :--- | :---|
| POWER |	Local en Cerrojo_Update (desde irqPower / PB1) |	Prioritaria sobre OK: enciende desde S0, inicia el cierre desde S4 y apaga a S0 en el resto (excepto S5).
| pressOK |	Local en Cerrojo_Update (desde irqOK / PA0) |	Confirma la lectura de códigos y el avance entre estados.
| D[4] |	uint8_t[4] |	Código secreto leído en S1_INICIO (ADC_CHANNEL_1, 2, 3, 8, escalado 0..9).
| guessD[4]	| uint8_t[4] |	Intento leído en S2_PREPARADO en los mismos canales ADC.
| intentos |	uint8_t |	Intentos restantes (inicializados en MAX_INTENTOS = 5).
| FlagLock1 |	uint8_t |	1 en S4_ABRE y S5_CIERRE, 0 en los demás estados.
| CurrentState |	Estado |	Estado actual de la FSM (visible en Live Expressions). |

El sistema debe poder apagarse en cualquier estado. En caso de que el cerrojo esté abierto, este deberá de cerrarse antes de apagarse.

| ESTADO | ¿Se puede apagar? | Acción al pulsar POWER |
| :--- | :--- | :--- |
| S0 | No aplica/ ya está apagado | El juego se enciende. |
| S1 | Sí | El juego se apaga. |
| S2 | Sí | El juego se apaga. |
| S3a,b,c | Sí | El juego se apaga. |
| S4 | Sí, tras cerrar | El juego pasa a S5 y después se apaga. |
| S5 | No | Se ignora POWER hasta que termine el cierre temporizado |
| S6 | Si | El juego se apaga. |
