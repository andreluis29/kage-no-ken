# Kage no Ken na Unreal

Base da nova versão. O jogo atual (`index.html` e `android/`) não depende desta pasta.

- `Source/KageNoKen/Core/`: regras do jogo em C++ puro (itens, atributos, golpes, dano, masmorras).
- `Tests/run.sh`: compara essas regras com as do `index.html`. Precisa de `g++` e `node`, não da Unreal.
- `Config/`: configurações do projeto e do APK.

O projeto ainda não foi compilado na Unreal. O fluxo `unreal-check.yml` verifica se a imagem
oficial da Epic tem suporte a Android; ele precisa do segredo `EPIC_GHCR_TOKEN`
(token do GitHub com `read:packages`, de uma conta vinculada à Epic).
A imagem da Epic não pode ser redistribuída: não a guarde em cache nem em artefatos.
