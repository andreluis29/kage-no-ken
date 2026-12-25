# 影の剣 Kage no Ken — Lâmina das Sombras

Jogo de ação samurai em 3D, em terceira pessoa, no estilo Sekiro (postura, deflexão, golpe final), que roda direto no navegador, no celular ou no PC.

São 25 fases em dois livros.

## Livro I

Cinco mundos abertos inspirados nas obras de **André Wenningkamp**:

| Mundo | Obra | Chefe |
|---|---|---|
| 小鳥 | Passarinho | Gavião Cinzento |
| 海 | Quero o mar, mãe | Ronin da Maré |
| 真 | A verdade | O Mascarado |
| 祈 | Oração | Monge do Silêncio |
| 影 | Eu e a sombra | A Sombra |

## Livro II: O Meio-Dia Eterno

Vinte fases que continuam a história depois de "Eu e a sombra". Os versos e textos foram escritos para o jogo.

| Fase | Nome | Arco | Chefe |
|---|---|---|---|
| 6 | 昼 O dia que não acaba | A Terra sem Sombra | Capitão sem Sono |
| 7 | 塩 O mar que recuou | A Terra sem Sombra | Colosso de Sal |
| 8 | 鏡 Os mil espelhos | A Terra sem Sombra | Dama do Reflexo |
| 9 | 井 O poço das sombras cortadas | A Terra sem Sombra | Irmãos Tesoura |
| 10 | 落 A queda | A Terra sem Sombra | Gavião do Sol |
| 11 | 裏 O mundo do avesso | O Avesso | Cobrador de Nomes |
| 12 | 市 O mercado dos esquecidos | O Avesso | Dona das Vozes |
| 13 | 雨 A chuva que cai para cima | O Avesso | Barqueiro de Tinta |
| 14 | 鐘 O templo sem sino | O Avesso | O Eco |
| 15 | 和 O outro lado de mim | O Avesso | A Sombra |
| 16 | 葵 O campo de girassóis | A Guerra do Sol | Porta-Estandarte do Sol |
| 17 | 橋 A ponte das cem lâminas | A Guerra do Sol | Hisame, Guardiã da Ponte |
| 18 | 炉 A forja do sol | A Guerra do Sol | Ferreiro Cego |
| 19 | 雪 Neve ao meio-dia | A Guerra do Sol | Caçadora Branca |
| 20 | 将 O general vazio | A Guerra do Sol | General Kurogane |
| 21 | 階 A escada de luz | O Meio-Dia Eterno | O Kage que Venceu |
| 22 | 庭 O jardim das horas paradas | O Meio-Dia Eterno | Jardineira das Horas |
| 23 | 幼 A casa do menino | O Meio-Dia Eterno | O Medo |
| 24 | 蝕 O eclipse | O Meio-Dia Eterno | Shōgo, Imperador do Meio-Dia |
| 25 | 夕 O primeiro pôr do sol | O Meio-Dia Eterno | Shōgo |

Para trocar títulos, versos, falas e nomes, procure `LIVRO II` no `index.html`: os textos das fases ficam juntos nesse bloco.

## Como jogar

- **Android:** baixe o `KageNoKen.apk` na aba [Releases](../../releases/latest) e instale. O APK é gerado automaticamente pelo GitHub Actions a cada atualização. Ele roda offline e em tela cheia.
- **Navegador:** acesse https://andreluis29.github.io/kage-no-ken/ ou abra o `index.html`.

- **Combate:** combo de 4 golpes, golpe forte carregado, deflexão perfeita e contra-golpe, investida, mergulho aéreo e 10 artes da espada.
- **Progressão:** katana, armadura e amuleto em 5 raridades, com atributos aleatórios, forja até +10, desmanche e relíquias únicas.
- **Final:** nas fases 15 e 25, quando o chefe cair, segure 守 (defender) para guardar a espada.
- **Mundo:** mapas abertos com raio de 200 m, 2 santuários, 14 acampamentos, 16 baús e minimapa, além de arenas com três provações.
- **Masmorras:** uma ou duas por fase, geradas por algoritmo, com salas, corredores, tochas e o Guardião das Profundezas no fim.
- **Trajes:** 16 trajes desbloqueáveis por conquistas (vencer arenas, abrir baús, conquistar masmorras, usar o domínio, completar ciclos).
- **Ultimate:** expansão de domínio 領域展開. São 8 domínios. Cada mundo do Livro I tem o seu: Céu dos Mil Pássaros, Maré da Mãe, Salão dos Espelhos da Verdade, Templo da Oração Silenciosa e Abismo: Eu e a Sombra. O Livro II traz mais três: Queda dos Mil Céus, Noite Emprestada e Eclipse.
- **Visual:** shaders exagerados com bloom, raios de sol, contorno de tinta e aberração cromática. Também há modo deus.

### Controles (PC)
WASD mover · Mouse câmera · Clique esq. combo · E (segurar) golpe forte · Clique dir. defender/defletir · Shift esquiva · Espaço pulo · Q arte · V domínio · R cabaça · F travar · X interagir · I inventário · G modo deus

No celular, os controles aparecem na tela (joystick e botões).

## Estrutura
- `index.html`: o jogo inteiro (three.js + shaders próprios)
- `android/`: app Android (WebView em tela cheia) que empacota o jogo
- `.github/workflows/apk.yml`: compila e assina o APK e publica como Release
- `.github/workflows/pages.yml`: publica a versão web no GitHub Pages

Feito com [three.js](https://threejs.org/).
