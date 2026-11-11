# Homework 5 - Stop the Counter!

## Descrierea Jocului
Acesta este un joc de reacție construit cu un microcontroler ESP32, un Shift Register 74HC595 și un display cu 7 segmente. Jucătorul trebuie să oprească o numărătoare inversă cât mai aproape de un număr țintă prestabilit. Cu cât valoarea oprită este mai aproape de țintă, cu atât rezultatul (eroarea) este mai bun.

## Controale
Interacțiunea se face exclusiv prin intermediul unui Joystick analogic:
* **Joystick SUS:** Pornește numărătoarea inversă de la valoarea inițială (9999).
* **Buton Joystick (Apăsare):** Oprește numărătoarea la valoarea curentă.
* **Joystick JOS:** Resetează jocul, aducându-l la starea inițială (afișează din nou ținta).

## Logica de Countdown
Numărătoarea este implementată într-un mod complet non-blocking. Când starea jocului devine `COUNTDOWN`, programul folosește funcția `millis()` pentru a verifica constant dacă a trecut timpul definit per unitate (ex: 1 ms). Dacă da, valoarea curentă scade cu 1. 

Viteza contorului este setată la un nivel optim, astfel încât să fie "playable" – jucătorul are suficient timp (câteva secunde) să urmărească numerele scăzând și să reacționeze când se apropie de țintă. Dacă jucătorul nu apasă butonul la timp, contorul se va opri automat când ajunge la valoarea `0`.

## Decizii Principale de Implementare
Pentru a îndeplini cerințele tehnice ale temei, codul a fost construit pe următoarele principii:
1. **Arhitectură Non-Blocking:** Nu a fost utilizată funcția `delay()`. Multiplexarea display-ului (la interval de 2ms) și numărătoarea inversă rulează pe timere independente (`millis()`). Astfel, afișajul rămâne aprins și stabil pe toată durata jocului, fără să clipească.
2. **Control prin Operații pe Biți (Bitwise):** Informația este trimisă către display prin cipul 74HC595 utilizând doar funcția nativă `shiftOut()` și măști de biți scrise manual (ex: `0b01111111`). Nu am folosit biblioteci externe pentru controlul display-ului.
3. **Eliminarea Zerourilor în Față (Blanking):** Am implementat o logică ce ascunde automat zerourile nesemnificative (Leading Zeros). De exemplu, numărul `42` apare doar pe ultimii doi digiți, în timp ce primii doi sunt stinși complet, trimițând masca `0b00000000`.
4. **Debouncing și Cooldown:** Semnalul butonului trece printr-un algoritm software de debouncing. De asemenea, la schimbarea stărilor din axa Y (SUS/JOS), s-a introdus un "cooldown" de 250ms bazat pe `millis()` pentru a preveni citirile multiple accidentale generate de revenirea fizică a arcului joystick-ului.

## Asamblare Hardware
*(Înlocuiește acest text cu o imagine clară a schemei circuitului și o fotografie a montajului tău fizic asamblat.)*
<img src="poze/Screenshot 2026-11-11 225243.png" width="400">
<img src="poze/WhatsApp Image 2026-11-11 at 22.52.06.jpeg" width="400">

## Demonstrație Video
[Demonstrație Video YouTube](https://youtu.be/013rA7s3R0I)
* [Link către demonstrația video pe YouTube sau Google Drive]
