# Shot

`Shot` e um jogo de tiro em C++ com SFML. O jogador escolhe nome e dificuldade, enfrenta alvos em posicoes aleatorias, tem tiros limitados por rodada e acumula pontos com base no tempo e nas tentativas.

## Como jogar

- No menu, digite o nome do jogador.
- Use `Up` e `Down` para escolher a dificuldade.
- Pressione `Enter` para iniciar.
- Durante a partida, use `Up` e `Down` para ajustar o angulo.
- Use `Left` e `Right` para ajustar a forca.
- Pressione `Space` para atirar.
- Pressione `Escape` para voltar ao menu.
- Ao fim da rodada, use `R` para reiniciar ou `M` para voltar ao menu.

## Recursos

- Menu inicial com selecao de dificuldade
- Sistema de pontuacao por tempo e tentativas
- Quantidade de alvos e tiros variando com a dificuldade
- Alvos aleatorios, um por vez
- Ranking de maiores pontuacoes salvo em `highscores.txt`

## Compilacao

Certifique-se de ter `SFML 3.x`, `CMake` e um compilador com suporte a `C++17`.

```bash
brew install sfml cmake
cmake -S . -B build
cmake --build build
```

## Execucao

```bash
./build/shot
```

## Dependencias

- SFML 3.x
- CMake
- C++17
