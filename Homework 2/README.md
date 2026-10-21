Analiza Circuitului Serie (5 V DC)

Acest document detaliază rezolvarea pentru un circuit simplu în serie compus dintr-o sursă de tensiune continuă de 5V, un LED (tensiune de deschidere estimată la 2V) și doi rezistori conectați în serie.

Parametrii inițiali cunoscuți:

Tensiunea sursei ($U_{sursa}$): 5V

Tensiunea nominală a LED-ului ($U_{LED}$): ~2V

Tensiunea care trebuie preluată de rezistori ($U_R$): $5V - 2V = 3V$

Rezistențele alese: $R_1 = 100 \Omega$ și $R_2 = 100 \Omega$

Rezolvare Cerința 2: Alegerea valorilor pentru un curent de 5-20 mA

Pentru a asigura un curent între 5 mA și 20 mA prin LED, am ales utilizarea a doi rezistori de $100 \Omega$ în serie.

Rezistența totală (echivalentă) a circuitului este:


$$R_{total} = R_1 + R_2 = 100 \Omega + 100 \Omega = 200 \Omega$$

Curentul teoretic așteptat prin circuit este calculat pe baza tensiunii care cade pe grupul de rezistori (3V):


$$I = \frac{U_R}{R_{total}} = \frac{3V}{200 \Omega} = 0.015 A = 15 mA$$

Concluzie: Curentul obținut de 15 mA se încadrează perfect în intervalul cerut de 5-20 mA, asigurând funcționarea în siguranță a LED-ului.
