# Animação GERAR → loop tocando

Cena em HTML que recria o Chord Code com as medidas e cores do plugin e progressões reais (`../dados/progressoes-exemplo.json`).
Tudo é função do tempo (`window.render(t)`), então dá pra exportar quadro a quadro sem perder frame.

## Ver no navegador
O navegador não deixa a página ler o JSON direto do disco, então sirva a pasta `art-assets`:

```
cd art-assets
python3 -m http.server 8000
```
e abra `http://localhost:8000/07-codigo/animacao/animacao-gerar.html?prog=trap-sombrio-4&formato=9x16`

Parâmetros: `prog` (id do JSON: pop-maior-4, trap-sombrio-4, rnb-romantico-4, jazz-nostalgico-4, house-divertido-4,
lofi-melancolico-4, funk-br-4, cinematic-epico-8, neosoul-emocional-8, padrao-2), `formato` (16x9, 9x16, 1x1), `bpm`, `dur`.

## Exportar MP4
Precisa de Node, `npm i playwright` e ffmpeg.

```
node render.cjs rnb-romantico-4 16x9 12 30     # prog, formato, segundos, fps
```
Sai em `saida/<prog>-<formato>.mp4` (sem áudio, fundo `#0B0D11`). Já tem dois exemplos em `saida/`.

## Linha do tempo da cena
| Tempo | O que acontece |
|---|---|
| 0 a 0,8 s | fundo com brilho, logo e resumo entram |
| 0,5 a 1,1 s | botão GERAR entra com overshoot |
| 1,6 s | clique no GERAR (encolhe, onda laranja) |
| 1,9 s em diante | painel do editor entra; acordes caem um a cada 110 ms; notas crescem |
| depois do último acorde + 0,5 s | play: cursor anda no BPM, acorde atual acende, nome grande aparece, barras do logo pulsam no tempo |

Pra sincronizar com um áudio: o play começa em `1,9 + 0,11 × nº de acordes + 0,5` s. Ponha o áudio do loop começando nesse ponto e use o mesmo BPM (`&bpm=`).
