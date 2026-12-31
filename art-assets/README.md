# Chord Code · art assets para vídeo

Tudo o que precisa pra criar vídeo sobre o Chord Code 2.0: conceito, marca, cores, fontes, telas reais, elementos em vetor, código pra animar, sons e textos. Cores, medidas e números foram tirados do código do plugin (`Source/`), não de memória.

**Comece pelo [CONTEXTO.md](CONTEXTO.md):** é o guia detalhado pra edição (o que é cada pedaço da tela, o que acontece por dentro, como animar, como soa, o que pode e o que não pode).

| Pasta | O que tem |
|---|---|
| [`01-conceito/`](01-conceito) | Conceitos v1, v2 e v3 (o v3 virou o 2.0) e a imagem comercial estilo Output |
| [`02-marca/`](02-marca) | Logo e ícone em SVG (texto em curvas) e PNG: escuro, claro, branco, preto, vertical, wordmark |
| [`03-cores/`](03-cores) | `tokens.json` (36 cores com uso e origem no código), `cores.css`, paleta `.gpl`, `paleta.png` |
| [`04-tipografia/`](04-tipografia) | Inter (OTF, licença OFL) |
| [`05-interface/`](05-interface) | Telas reais em 4x geradas do código atual, recortes e telas com fundo transparente, **mapa da tela** numerado com coordenadas |
| [`06-elementos-vetor/`](06-elementos-vetor) | 224 SVGs: ícones, botões, chips, pills, knobs em todos os níveis, blocos de acorde, notas, piano roll de 10 progressões reais, painéis. Prévia em `PREVIA.png` |
| [`07-codigo/`](07-codigo) | Progressões reais do motor em JSON, cena animada em HTML (GERAR → loop tocando) com exportação em MP4, geradores |
| [`08-som/`](08-som) | Os 24 timbres (MP3 320) e um loop de exemplo |
| [`09-fundos/`](09-fundos) | Fundos com o brilho laranja em 6 tamanhos |
| [`10-pecas-prontas/`](10-pecas-prontas) | Post, story, banner, thumbnail e anúncio do FX |

## Resumo da identidade
- Fundo `#0B0D11`, painel `#0F1217`, um destaque só: laranja `#FF5A0A` → `#FF9D3B` → `#FF8C3A`.
- Cor do acorde = função: tônica `#FF7A12`, subdominante `#E6B26A`, dominante `#FF5470`.
- Inter: Bold nos títulos, SemiBold nos valores e botões, caixa alta só em rótulos e botões.
- Clean, na linha de Output, Ozone e FabFilter.

## Gerar de novo
- Telas: build Linux do plugin e `CC_SNAPSHOT_SCALE=4 xvfb-run -a chordcode_audio_tests <pasta>`.
- Timbres: `chordcode_audio_tests timbres <pasta>`.
- Vetores: `pip install fonttools && python3 art-assets/07-codigo/ferramentas/gerar-vetores.py`.
- Progressões: ver o topo de `07-codigo/ferramentas/exportar-progressoes.cpp`.
- Animação: `07-codigo/animacao/LEIA.md`.

Gerado em 31/12/2026 a partir do Chord Code 2.0 (PR #9).
