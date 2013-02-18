# Calculadora Profissional em C++

Meu primeiro projeto em C++. Uma calculadora com interface grafica feita usando a API do Windows.

## Sobre o projeto

Quando comecei a aprender C++ quis criar algo que eu usasse no dia a dia. Escolhi fazer uma calculadora porque parecia simples mas aprendi bastante no processo, principalmente sobre como funciona a API do Windows para criar janelas e botoes.

## O que ela faz

- Operacoes basicas: soma, subtracao, multiplicacao e divisao
- Memoria: MC, MR, MS, M+ e M-
- Funcoes matematicas: raiz quadrada, potencia, fatorial, inverso, porcentagem
- Trigonometria em graus: seno, cosseno e tangente
- Logaritmos: log base 10 e logaritmo natural
- Constantes: pi e numero de Euler
- Parenteses para calculos mais complexos
- Suporte ao teclado alem dos botoes

## Como compilar

Precisa do Dev-C++ ou do MinGW instalado.

No Dev-C++ abra o arquivo `calculadora.cpp` e clique em Compilar e Executar.

Ou pelo terminal:
```
g++ -o Calculadora.exe calculadora.cpp -lgdi32 -luser32 -mwindows
```

## Tecnologias usadas

- C++
- Win32 API (windows.h)
- math.h

## O que aprendi

Aprendi como criar janelas, botoes e controles no Windows sem nenhuma biblioteca externa. Tambem aprendi sobre tratamento de erros matematicos como divisao por zero e raiz de numero negativo.

---

Autor: Douglas Machado
