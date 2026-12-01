# Checklist — NuvioXbox360

Atualizado em 01/12/2026. A falha de carregamento dos vídeos continua em investigação.

O projeto já tem cliente BitTorrent nativo experimental. O build local mais novo
habilita o arquivo de diagnóstico; essas alterações ainda não estão na release
alpha.3. A decompilação do PC é parcial e o decoder GPU ainda não foi integrado.

## 1. Prioridade: descobrir por que o vídeo não abre

- [ ] Testar o XEX local no console com um arquivo H.264 até 720p e áudio AAC.
- [ ] Reproduzir uma falha e conferir o `errores.txt` antes de reabrir o app, pois ele é recriado na inicialização.
- [ ] Identificar a etapa da falha: DNS/TLS, HTTP, peers/metadados, demuxer, decoder ou saída de áudio/vídeo.
- [ ] Revisar os logs para impedir exposição de tokens, cabeçalhos privados e URLs completas, inclusive nas mensagens de erro.
- [ ] Corrigir a causa confirmada e repetir os testes de arquivo local, HTTP e torrent.
- [ ] Validar cancelamento, pausa, busca e sincronização de áudio/vídeo no console.

## 2. Torrentio e BitTorrent nativo

- [ ] Comparar os contratos do PC com o tratamento atual de `infoHash`, `fileIdx`, nome do arquivo e trackers.
- [ ] Validar descoberta de peers por trackers/DHT e recuperação de metadados com fontes de teste autorizadas.
- [ ] Testar leitura contínua, recuperação de falhas e seleção de episódios em torrents com vários arquivos.
- [ ] Medir uso de memória, buffering e comportamento com poucos peers.

Debrid é uma alternativa opcional. Não é necessário começar um motor do zero;
a DLL Windows x64 do PC não roda no Xbox.

## 3. Decoder H.264 por GPU — experimental

- [ ] Preparar uma integração isolada usando o código do TubeBox360 como referência, preservando créditos e licenças.
- [ ] Manter o FFmpeg para demuxar MP4/MKV e adaptar os pacotes H.264 para Annex B, com SPS/PPS e timestamps.
- [ ] Integrar XAV, desenho dos frames, filas, threads e encerramento sem conflitar com a interface.
- [ ] Verificar a dependência da versão do componente de vídeo do dashboard e a recuperação de travamentos.
- [ ] Validar primeiro 720p e depois 1080p, medindo memória, fluidez e sincronização; manter o caminho por software.
- [ ] Alterar o bloqueio de 1080p somente após comprovar suporte no console.

Essa integração não acrescenta HEVC, AV1, DRM ou vídeo de 10 bits.

## 4. Áudio, formatos e rede

- [ ] Habilitar e testar o decoder Vorbis no FFmpeg/XDK.
- [ ] Portar um decoder Opus compatível ou atualizar o FFmpeg com os ajustes necessários.
- [ ] Validar filtros dos addons para H.264 até 720p ou configurar o conversor externo para fontes incompatíveis.
- [ ] Testar a conversão de fontes reais e magnets por um TorrServer configurado, incluindo arquivos longos.
- [ ] Investigar provedores que exigem TLS 1.3 e adaptar uma biblioteca compatível. O port mbedTLS 2.28.8 do TubeBox360 continua em TLS 1.2.

Detalhes em [compatibilidade de reprodução](PLAYBACK-CHECKLIST.md) e
[conversão no PC](TRANSCODING.md).

## 5. Código decompilado do PC

- [ ] Recuperar ou conferir pelo bytecode os 60 métodos com falha em 42 arquivos, principalmente `P2pStreamingEngine.startStreamLocked`.
- [ ] Revisar os 435 arquivos com avisos de fluxo não totalmente reconstruído, priorizando os módulos usados no port.
- [ ] Separar cores reais das máscaras internas do Compose na paleta extraída.
- [ ] Usar os métodos recuperados, tokens e rotas como referência e validar cada adaptação nativa.

Esses números vêm da verificação local atual. Os arquivos Java e a instalação
do PC continuam fora da publicação. A lógica interna da DLL não foi decompilada.

## 6. Interface e recursos pendentes

- [ ] Aproximar as demais telas do visual do PC, adaptando layout e foco ao controle e à resolução do Xbox.
- [ ] Testar QR login, troca de conta/perfil e busca com addons reais no console.
- [ ] Implementar e validar legendas e seleção de faixas de áudio.
- [ ] Completar o desbloqueio de perfis protegidos por PIN.
- [ ] Persistir o cache de catálogo/imagens entre sessões, respeitando a troca de conta e perfil.
- [ ] Implementar as opções de configurações atualmente desativadas ou manter indicação clara de indisponibilidade.

## 7. Validação e próxima entrega

- [ ] Medir RAM, taxa de quadros, buffering, estabilidade e sincronização durante reprodução prolongada.
- [ ] Dar ao próximo build uma identificação diferente para distingui-lo da alpha.3.
- [ ] Rodar os testes afetados e o build completo com as bibliotecas atualizadas e auditoria Xenon.
- [ ] Sincronizar os fontes locais de diagnóstico/player com o GitHub e publicar XEX, fontes, notas e hashes correspondentes.
- [ ] Atualizar a checklist conforme houver evidência de implementação e testes.

Um build aprovado não comprova reprodução no console. Acompanhe a
[falha de reprodução #4](https://github.com/heltindev/NuvioXbox360/issues/4).
