# Laboratório de eletrônica

Estudos e projetos de eletrônica com ESP32.

## O que tem aqui

| Pasta | Conteúdo |
|---|---|
| [`projetos/`](projetos) | Códigos para o ESP32, um projeto por pasta |
| [`bibliotecas/`](bibliotecas) | Classes usadas por mais de um projeto |
| [`guia-fundamentos/`](guia-fundamentos) | Guia interativo: tensão, corrente, resistores, componentes, pinos e PWM |
| [`protoboard/`](protoboard) | Editor de protoboard que aponta erros de ligação, como LED sem resistor e curto-circuito |

O guia e o editor são páginas web. Baixe o repositório e abra o `index.html` de cada pasta no navegador.

## Bibliotecas

| Biblioteca | O que faz | Precisa de |
|---|---|---|
| `DistanceSensor` | Lê a distância do sensor HC-SR04 | |
| `RobotFace` | Rosto que pisca, olha para os lados e muda de expressão | U8g2 |
| `WalkingBuddy` | Boneco que passeia pela tela e dá zoom no rosto quando percebe alguém | U8g2, `RobotFace` |

Para instalar no Mac ou Linux, rode uma vez, na pasta do repositório:

```bash
ln -s "$PWD"/bibliotecas/* ~/Documents/Arduino/libraries/
```

O comando cria um link para cada biblioteca: a Arduino IDE passa a usar a pasta do repositório, sem cópia. Se preferir, copie as pastas para `Documents/Arduino/libraries`.

A U8g2 (autor: oliver) vem do gerenciador de bibliotecas da Arduino IDE.

## Projetos

### wifi-led-control

Sete LEDs com quatro efeitos de luz, acionados por uma página web ou por um interruptor.

**Peças**

- ESP32 DevKit V1 (30 pinos)
- 7 LEDs
- 7 resistores de 220 Ω, um para cada LED
- 1 interruptor
- Protoboard e jumpers

**Ligações**

| Pino do ESP32 | Vai para |
|---|---|
| 16 (RX2), 17 (TX2), 18, 19, 21, 22, 23 | resistor → perna longa do LED; perna curta → GND |
| 4 | um terminal da ponta do interruptor |
| GND | terminal do meio do interruptor |

O interruptor usa o resistor interno do ESP32 (`INPUT_PULLUP`), então não precisa de outro.

**Como rodar**

1. Instale a [Arduino IDE](https://www.arduino.cc/en/software) e, no gerenciador de placas, o pacote **esp32** da Espressif (uso a versão 3.3.12).
2. Na pasta do projeto, copie o arquivo de exemplo e preencha com a sua rede de 2,4 GHz:

   ```bash
   cp segredos.exemplo.h segredos.h
   ```

3. Abra `wifi-led-control.ino`, escolha a placa **DOIT ESP32 DEVKIT V1** e envie.
4. No monitor serial, em 115200, veja o endereço IP. Com o celular ou o computador na mesma rede, abra esse IP ou <http://testes.local>.

**Efeitos**

| Endereço | Efeito |
|---|---|
| `/db` | Dois LEDs andam juntos, ida e volta |
| `/fo` | Os LEDs acendem em sequência e apagam, com um a menos por vez |
| `/sl` | Acendem um a um e apagam na ordem inversa |
| `/il` | Um LED por vez, ida e volta |

Com o interruptor ligado, os quatro efeitos se repetem sem parar.

**Limitação conhecida:** a página só responde quando o efeito atual termina, porque o código usa `delay`.

### ultrasonic-distance

Mede a distância com o sensor ultrassônico HC-SR04 e mostra em centímetros no monitor serial.

**Peças**

- ESP32 DevKit V1 (30 pinos)
- Sensor HC-SR04 (5 V)
- 3 resistores de 10 kΩ
- Protoboard e jumpers

**Ligações**

| Sensor | Vai para |
|---|---|
| VCC | VIN (5 V) |
| GND | GND |
| TRIG | 27 |
| ECHO | 34, **passando pelo divisor de tensão** |

O ECHO devolve 5 V, e o ESP32 aceita no máximo 3,3 V. Três resistores iguais em série baixam o sinal:

```
ECHO (5 V) ──[10k]──●──[10k]──[10k]── GND
                    │
                 GPIO 34 (3,3 V)
```

**Como rodar**

Instale a biblioteca [DistanceSensor](#bibliotecas), abra `ultrasonic-distance.ino`, envie para a placa e veja o monitor serial em 115200. O valor `999` significa que nenhum eco voltou: caminho livre ou sensor desconectado.

### leds-by-distance

Seis LEDs que mostram a distância de um objeto, como um sensor de estacionamento.

| Distância | LEDs acesos | Pinos |
|---|---|---|
| Mais de 80 cm | OK | 17 (TX2), 18 |
| De 40 a 80 cm | Atenção | 19, 21 |
| Até 40 cm | Perigo | 22, 23 |

Use a mesma montagem do `ultrasonic-distance` e acrescente 6 LEDs, cada um com o seu resistor de 220 Ω: pino → resistor → perna longa do LED; perna curta → GND.

**Limitação conhecida:** sem eco, os LEDs de OK acendem, mesmo que o sensor esteja desconectado.

### oled-distance

Mostra a distância do sensor, em centímetros, no meio de um display OLED.

**Peças**

- As mesmas do `ultrasonic-distance`
- Display OLED 0,96" I2C de 128x64 (SSD1306)

**Ligações**

Use a mesma montagem do `ultrasonic-distance` e acrescente o display:

| Display | Vai para |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | 32 |
| SCL | 33 |

Confira os nomes escritos no display: em alguns modelos, VCC e GND vêm em posições trocadas.

**Como rodar**

1. No gerenciador de bibliotecas da Arduino IDE, instale a **U8g2** (autor: oliver).
2. Abra `oled-distance.ino` e envie para a placa.

Se nenhum eco voltar, o display mostra uma mensagem de erro no lugar da distância.

### oled-robot-by-distance

Um rosto de robô no display OLED, que pisca, olha para os lados e muda de expressão conforme a distância.

| Distância | Expressão |
|---|---|
| 90 cm ou mais | Sério |
| De 30 a 90 cm | Feliz |
| Menos de 30 cm | Bravo |

Usa as mesmas peças e ligações do `oled-distance`. Bibliotecas: U8g2, `DistanceSensor` e `RobotFace`.

Para ver o rosto sem o sensor, mude `USE_SENSOR` para `false` no começo do código. As expressões passam a trocar a cada 4 segundos, incluindo uma quarta, a de surpreso.

**Limitação conhecida:** sem eco, o rosto fica sério, mesmo que o sensor esteja desconectado.

### walking-buddy-by-distance

Um boneco que passeia pelo display OLED. Ele sorteia para onde ir, a velocidade e o que fazer nas pausas. Quando alguém chega perto, a câmera dá zoom até o rosto encher a tela.

| Situação | O que acontece |
|---|---|
| Ninguém por perto | O boneco anda ou corre para os lados, para o fundo e para a frente. Nas pausas, olha em volta, coça a cabeça, pula, acena, dança, se espreguiça, chuta uma bola, senta ou dorme |
| Alguém a menos de 30 cm | Ele se assusta, e o zoom mostra o rosto feliz |
| A pessoa continua ali | Fica sério depois de 5,5 s e bravo depois de 9,5 s |
| A pessoa passa de 40 cm | Depois de 1 s, o zoom volta. Às vezes ele dá tchau antes de retomar o passeio |

Usa as mesmas peças e ligações do `oled-distance`. Bibliotecas: U8g2, `DistanceSensor`, `RobotFace` e `WalkingBuddy`.

**Limitação conhecida:** sem eco, o boneco continua passeando, mesmo que o sensor esteja desconectado.

## Cuidados

- Os pinos do ESP32 aceitam no máximo 3,3 V. Sensores de 5 V precisam de um divisor de tensão no sinal.
- Todo LED precisa do seu próprio resistor.
- Desligue o USB antes de mexer nos fios.
- A página não tem senha. Use só na rede de casa e não a exponha na internet.
- O `segredos.h` guarda a senha do Wi-Fi e fica fora do Git. Nunca coloque a senha no `segredos.exemplo.h`.
