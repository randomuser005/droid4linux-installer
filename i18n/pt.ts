<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="pt_BR" sourcelanguage="en">
<context>
    <name>Installer</name>
    <message>
        <source>Permission denied</source>
        <translation>Permissão negada</translation>
    </message>
    <message>
        <source>Run ls -l /dev/kvm and id. If the kvm group owns the device and has read/write access, </source>
        <translation>Execute ls -l /dev/kvm e id. Se o grupo kvm for o proprietário e tiver permissão de leitura e escrita, </translation>
    </message>
    <message>
        <source>ask your administrator to add your account to that group. Sign out and back in, then recheck.</source>
        <translation>peça ao administrador para adicionar sua conta ao grupo. Saia da sessão, entre de novo e repita a verificação.</translation>
    </message>
    <message>
        <source>Enable CPU virtualization in firmware. Check the host module with lsmod | grep kvm. </source>
        <translation>Ative a virtualização no firmware. Verifique o módulo do sistema com lsmod | grep kvm. </translation>
    </message>
    <message>
        <source>If missing, an administrator can load it with sudo modprobe </source>
        <translation>Se estiver ausente, o administrador pode carregá-lo com sudo modprobe </translation>
    </message>
    <message>
        <source>VM creation failed</source>
        <translation>Falha ao criar a máquina virtual</translation>
    </message>
    <message>
        <source>Check firmware virtualization, nested VM support and conflicting hypervisors. Inspect kernel logs for KVM errors.</source>
        <translation>Verifique a virtualização no firmware, o suporte à virtualização aninhada e conflitos com outros virtualizadores. Procure erros de KVM no registro do kernel.</translation>
    </message>
    <message>
        <source>Created a test VM</source>
        <translation>Máquina de teste criada</translation>
    </message>
    <message>
        <source>The empty test VM was closed immediately. No guest code ran.</source>
        <translation>A máquina de teste vazia foi fechada imediatamente. Nenhum código convidado foi executado.</translation>
    </message>
    <message>
        <source>Virtualization</source>
        <translation>Virtualização</translation>
    </message>
    <message>
        <source>Available through KVM</source>
        <translation>Disponível pelo KVM</translation>
    </message>
    <message>
        <source>CPU flags unavailable</source>
        <translation>Recursos do processador indisponíveis</translation>
    </message>
    <message>
        <source>Hardware virtualization is working. You can keep your current firmware settings.</source>
        <translation>A virtualização está funcionando. Mantenha os ajustes atuais do firmware.</translation>
    </message>
    <message>
        <source>In BIOS/UEFI, enable </source>
        <translation>No BIOS/UEFI, ative </translation>
    </message>
    <message>
        <source>. Save and restart. Inside another VM, enable nested virtualization on the outer host.</source>
        <translation>. Salve e reinicie. Dentro de outra máquina virtual, ative a virtualização aninhada no sistema principal.</translation>
    </message>
    <message>
        <source>Memory</source>
        <translation>Memória</translation>
    </message>
    <message>
        <source>%1 GiB available of %2 GiB</source>
        <translation>%1 GiB disponíveis de %2 GiB</translation>
    </message>
    <message>
        <source>Close memory-intensive applications before booting. The guest needs at least 2 GiB. Leave memory for Linux.</source>
        <translation>Feche programas que usam muita memória. O Android precisa de pelo menos 2 GiB. Reserve memória para o Linux.</translation>
    </message>
    <message>
        <source>Processor</source>
        <translation>Processador</translation>
    </message>
    <message>
        <source>%1 logical CPUs</source>
        <translation>%1 processadores lógicos</translation>
    </message>
    <message>
        <source>Storage</source>
        <translation>Armazenamento</translation>
    </message>
    <message>
        <source>%1 GiB free</source>
        <translation>%1 GiB livres</translation>
    </message>
    <message>
        <source>Allow about 3 GiB per new image. Local images are copied so the original file can be moved later.</source>
        <translation>Reserve cerca de 3 GiB por imagem. O instalador copia as imagens locais para que você possa mover o arquivo original depois.</translation>
    </message>
    <message>
        <source>Not found</source>
        <translation>Não encontrado</translation>
    </message>
    <message>
        <source> with SDL</source>
        <translation> com SDL</translation>
    </message>
    <message>
        <source> without SDL</source>
        <translation> sem SDL</translation>
    </message>
    <message>
        <source>Install QEMU 9.2+ with SDL, KVM and user networking. On Arch or CachyOS, install qemu-desktop.</source>
        <translation>Instale o QEMU 9.2 ou posterior com SDL, KVM e rede. No Arch ou CachyOS, instale qemu-desktop.</translation>
    </message>
    <message>
        <source>Missing virtio-gpu-gl-pci</source>
        <translation>Falta virtio-gpu-gl-pci</translation>
    </message>
    <message>
        <source>EGL unconfirmed</source>
        <translation>EGL não confirmado</translation>
    </message>
    <message>
        <source>Install virglrenderer, QEMU OpenGL support and the correct graphics driver. Run eglinfo -B to check hardware rendering. Verify acceleration inside Android after boot.</source>
        <translation>Instale virglrenderer, suporte OpenGL do QEMU e o driver gráfico correto. Execute eglinfo -B e confirme a aceleração no Android após iniciar.</translation>
    </message>
    <message>
        <source>Venus available for testing</source>
        <translation>Venus disponível para teste</translation>
    </message>
    <message>
        <source>Venus unavailable</source>
        <translation>Venus indisponível</translation>
    </message>
    <message>
        <source>Use VirGL first. Host Vulkan support does not guarantee guest Vulkan. Check vulkaninfo --summary and the vendor's Vulkan driver.</source>
        <translation>Comece com VirGL. Vulkan no Linux não garante Vulkan no Android. Verifique vulkaninfo --summary e o driver do fabricante.</translation>
    </message>
    <message>
        <source>Display</source>
        <translation>Tela</translation>
    </message>
    <message>
        <source>No graphical session</source>
        <translation>Sem sessão gráfica</translation>
    </message>
    <message>
        <source>X11 / XWayland embedding</source>
        <translation>Integração X11 / XWayland</translation>
    </message>
    <message>
        <source>Install Android Platform Tools and put adb on PATH for boot detection and Launcher3 setup.</source>
        <translation>Instale o Android Platform Tools e adicione o adb ao PATH para detectar a inicialização e configurar o Launcher3.</translation>
    </message>
    <message>
        <source>Install curl for downloads and GitHub updates. Local ISOs work offline.</source>
        <translation>Instale curl para baixar arquivos e atualizações do GitHub. Imagens locais funcionam sem internet.</translation>
    </message>
    <message>
        <source>Install bsdtar from libarchive to read Bliss OS images.</source>
        <translation>Instale bsdtar do libarchive para ler imagens do Bliss OS.</translation>
    </message>
    <message>
        <source>FAIL</source>
        <translation>FALHA</translation>
    </message>
    <message>
        <source>WARN</source>
        <translation>AVISO</translation>
    </message>
    <message>
        <source>Recommended: --memory %1 --cores %2 --graphics virgl%3</source>
        <translation>Recomendação: --memory %1 --cores %2 --graphics virgl%3</translation>
    </message>
    <message>
        <source>Resolve the failed checks and try again.</source>
        <translation>Corrija os problemas apontados e tente novamente.</translation>
    </message>
    <message>
        <source>Insufficient available memory. Reduce guest RAM or close applications.</source>
        <translation>Memória insuficiente. Reduza a memória da instância ou feche aplicativos.</translation>
    </message>
    <message>
        <source>Venus is unavailable. Select VirGL.</source>
        <translation>Venus indisponível. Selecione VirGL.</translation>
    </message>
    <message>
        <source>Cancelled.</source>
        <translation>Cancelado.</translation>
    </message>
    <message>
        <source>Cannot create </source>
        <translation>Não foi possível criar </translation>
    </message>
    <message>
        <source>Cannot write </source>
        <translation>Não foi possível gravar </translation>
    </message>
    <message>
        <source>Cannot mark executable: </source>
        <translation>Não foi possível tornar executável: </translation>
    </message>
    <message>
        <source>Cannot save </source>
        <translation>Não foi possível salvar </translation>
    </message>
    <message>
        <source>Cannot read </source>
        <translation>Não foi possível ler </translation>
    </message>
    <message>
        <source>Cannot start </source>
        <translation>Não foi possível iniciar </translation>
    </message>
    <message>
        <source>. Check that it is installed.</source>
        <translation>. Verifique se está instalado.</translation>
    </message>
    <message>
        <source> timed out.</source>
        <translation> excedeu o tempo limite.</translation>
    </message>
    <message>
        <source>Failed to read </source>
        <translation>Falha ao ler </translation>
    </message>
    <message>
        <source>Cannot copy the ISO. </source>
        <translation>Não foi possível copiar a ISO. </translation>
    </message>
    <message>
        <source>Copying local ISO…</source>
        <translation>Copiando ISO local…</translation>
    </message>
    <message>
        <source>Verifying SHA-256…</source>
        <translation>Verificando SHA-256…</translation>
    </message>
    <message>
        <source>Choose an ISO 9660 image of Bliss OS.</source>
        <translation>Escolha uma imagem ISO 9660 do Bliss OS.</translation>
    </message>
    <message>
        <source>Incompatible ISO. Expected kernel and initrd.img at the root.</source>
        <translation>ISO incompatível. Os arquivos kernel e initrd.img devem estar na raiz.</translation>
    </message>
    <message>
        <source>No verified cached image. Select a local ISO or enable downloads.</source>
        <translation>Nenhuma imagem verificada em cache. Escolha uma ISO local ou permita downloads.</translation>
    </message>
    <message>
        <source>Not enough free space to store the ISO. Free up space and try again.</source>
        <translation>Espaço insuficiente para a ISO. Libere espaço e tente novamente.</translation>
    </message>
    <message>
        <source>Cannot stage ISO. </source>
        <translation>Não foi possível preparar a ISO. </translation>
    </message>
    <message>
        <source>Choose a readable local ISO file.</source>
        <translation>Escolha uma ISO local que possa ser lida.</translation>
    </message>
    <message>
        <source>Cannot save the ISO. Check available space.</source>
        <translation>Não foi possível salvar a ISO. Confira o espaço disponível.</translation>
    </message>
    <message>
        <source>Downloading </source>
        <translation>Baixando </translation>
    </message>
    <message>
        <source>Bliss OS checksum mismatch. The download was discarded.</source>
        <translation>A verificação do Bliss OS falhou. O download foi descartado.</translation>
    </message>
    <message>
        <source>Cannot save the verified ISO.</source>
        <translation>Não foi possível salvar a ISO verificada.</translation>
    </message>
    <message>
        <source>Invalid emulator version.</source>
        <translation>Versão inválida do emulador.</translation>
    </message>
    <message>
        <source>Verifying droid4linux </source>
        <translation>Verificando droid4linux </translation>
    </message>
    <message>
        <source>Emulator checksum mismatch. The previous installation is unchanged.</source>
        <translation>A verificação do emulador falhou. A instalação anterior foi mantida.</translation>
    </message>
    <message>
        <source>Cannot prepare the emulator for testing.</source>
        <translation>Não foi possível preparar o emulador para teste.</translation>
    </message>
    <message>
        <source> is up to date.</source>
        <translation> está atualizado.</translation>
    </message>
    <message>
        <source>Cannot stage the emulator update.</source>
        <translation>Não foi possível preparar a atualização do emulador.</translation>
    </message>
    <message>
        <source>Downloading droid4linux </source>
        <translation>Baixando droid4linux </translation>
    </message>
    <message>
        <source>Updated droid4linux to </source>
        <translation>droid4linux atualizado para </translation>
    </message>
    <message>
        <source>Invalid application directory.</source>
        <translation>Pasta de aplicativos inválida.</translation>
    </message>
    <message>
        <source>Cannot prepare the GitHub release check.</source>
        <translation>Não foi possível preparar a consulta ao GitHub.</translation>
    </message>
    <message>
        <source>Checking GitHub for emulator updates…</source>
        <translation>Buscando atualizações do emulador no GitHub…</translation>
    </message>
    <message>
        <source>Expected a published GitHub release.</source>
        <translation>Era esperada uma versão publicada no GitHub.</translation>
    </message>
    <message>
        <source>The GitHub release has no valid SHA-256 digest.</source>
        <translation>A versão no GitHub não possui um resumo SHA-256 válido.</translation>
    </message>
    <message>
        <source>The latest release does not contain </source>
        <translation>A versão mais recente não contém </translation>
    </message>
    <message>
        <source>Another installation or update is in progress.</source>
        <translation>Outra instalação ou atualização está em andamento.</translation>
    </message>
    <message>
        <source> Update check skipped. </source>
        <translation> Verificação de atualizações ignorada. </translation>
    </message>
    <message>
        <source>Installed droid4linux </source>
        <translation>Instalado o droid4linux </translation>
    </message>
    <message>
        <source>Install droid4linux first.</source>
        <translation>Instale o droid4linux primeiro.</translation>
    </message>
    <message>
        <source>Update skipped. </source>
        <translation>Atualização ignorada. </translation>
    </message>
    <message>
        <source>Missing installation files. Please reinstall.</source>
        <translation>Faltam arquivos da instalação. Reinstale o programa.</translation>
    </message>
    <message>
        <source>Install and update droid4linux for the current user.
</source>
        <translation>Instale e atualize o droid4linux para o usuário atual.
</translation>
    </message>
    <message>
        <source>Run without arguments for the graphical installer. Live sessions discard guest data.</source>
        <translation>Execute sem argumentos para abrir o instalador gráfico. Sessões Live descartam os dados ao encerrar.</translation>
    </message>
    <message>
        <source>diagnose, install, update, launch, status or uninstall</source>
        <translation>diagnose, install, update, launch, status ou uninstall</translation>
    </message>
    <message>
        <source>Guest RAM in GiB (2–16, default: recommended).</source>
        <translation>Memória do Android em GiB (2–16, padrão recomendado).</translation>
    </message>
    <message>
        <source>Graphics backend (default: virgl).</source>
        <translation>Modo gráfico (padrão virgl).</translation>
    </message>
    <message>
        <source>Stage files even if host checks fail.</source>
        <translation>Preparar arquivos mesmo se a verificação falhar.</translation>
    </message>
    <message>
        <source>Download Bliss OS 16.9.7 FOSS (default) or GApps with Google Play Services.</source>
        <translation>Baixar Bliss OS 16.9.7 FOSS (padrão) ou GApps com Google Play Services.</translation>
    </message>
    <message>
        <source>Copy a local Bliss OS ISO instead of downloading one.</source>
        <translation>Copiar uma ISO local do Bliss OS em vez de baixar.</translation>
    </message>
    <message>
        <source>Disable automatic emulator updates for this installation.</source>
        <translation>Desativar atualizações automáticas do emulador nesta instalação.</translation>
    </message>
    <message>
        <source>Use a local or cached image, or skip the launch update check.</source>
        <translation>Usar uma imagem local ou em cache, ou pular a verificação ao iniciar.</translation>
    </message>
    <message>
        <source>Open the instance manager (with launch).</source>
        <translation>Abrir o gerenciador de instâncias (com launch).</translation>
    </message>
    <message>
        <source>Start the default Android instance (with launch).</source>
        <translation>Iniciar a instância padrão (com launch).</translation>
    </message>
    <message>
        <source>Bliss OS 16.9.7 is archived. Live sessions are temporary.</source>
        <translation>O Bliss OS 16.9.7 foi arquivado. Sessões Live são temporárias.</translation>
    </message>
    <message>
        <source>Error: </source>
        <translation>Erro: </translation>
    </message>
    <message>
        <source>Android on Linux</source>
        <translation>Android no Linux</translation>
    </message>
    <message>
        <source>System Details</source>
        <translation>Detalhes do sistema</translation>
    </message>
    <message>
        <source>These checks only inspect your system. Nothing is changed automatically.</source>
        <translation>Estas verificações apenas consultam o sistema. Nada será alterado automaticamente.</translation>
    </message>
    <message>
        <source>Component</source>
        <translation>Componente</translation>
    </message>
    <message>
        <source>Status</source>
        <translation>Estado</translation>
    </message>
    <message>
        <source>Details</source>
        <translation>Detalhes</translation>
    </message>
    <message>
        <source>Ready</source>
        <translation>Pronto</translation>
    </message>
    <message>
        <source>Review</source>
        <translation>Revisar</translation>
    </message>
    <message>
        <source>Failed</source>
        <translation>Falhou</translation>
    </message>
    <message>
        <source>droid4linux Setup</source>
        <translation>Instalação do droid4linux</translation>
    </message>
    <message>
        <source>Setup</source>
        <translation>Instalação</translation>
    </message>
    <message>
        <source>Cancelling…</source>
        <translation>Cancelando…</translation>
    </message>
    <message>
        <source>Android image</source>
        <translation>Imagem do Android</translation>
    </message>
    <message>
        <source>Download Bliss OS 16.9.7</source>
        <translation>Baixar Bliss OS 16.9.7</translation>
    </message>
    <message>
        <source>FOSS — no Google Play Services (2.3 GB)</source>
        <translation>FOSS — sem Google Play Services (2,3 GB)</translation>
    </message>
    <message>
        <source>GApps — with Google Play Services (2.4 GB)</source>
        <translation>GApps — com Google Play Services (2,4 GB)</translation>
    </message>
    <message>
        <source>Bliss OS edition</source>
        <translation>Edição do Bliss OS</translation>
    </message>
    <message>
        <source>Archived images from SourceForge, verified with SHA-256.</source>
        <translation>Imagens arquivadas no SourceForge, verificadas com SHA-256.</translation>
    </message>
    <message>
        <source>Use a local ISO file</source>
        <translation>Usar um arquivo ISO local</translation>
    </message>
    <message>
        <source>Choose a trusted Bliss OS ISO</source>
        <translation>Escolha uma ISO confiável do Bliss OS</translation>
    </message>
    <message>
        <source>Local ISO path</source>
        <translation>Caminho da ISO local</translation>
    </message>
    <message>
        <source>Browse…</source>
        <translation>Procurar…</translation>
    </message>
    <message>
        <source>Check GitHub for droid4linux updates automatically</source>
        <translation>Buscar atualizações do droid4linux no GitHub automaticamente</translation>
    </message>
    <message>
        <source>Checking system requirements…</source>
        <translation>Verificando requisitos do sistema…</translation>
    </message>
    <message>
        <source>Inspecting virtualization, memory, GPU and required tools.</source>
        <translation>Verificando virtualização, memória, gráficos e ferramentas.</translation>
    </message>
    <message>
        <source>Recheck</source>
        <translation>Verificar de novo</translation>
    </message>
    <message>
        <source>Installs to </source>
        <translation>Instalação em </translation>
    </message>
    <message>
        <source>Back</source>
        <translation>Voltar</translation>
    </message>
    <message>
        <source>Close</source>
        <translation>Fechar</translation>
    </message>
    <message>
        <source>Install</source>
        <translation>Instalar</translation>
    </message>
    <message>
        <source>Select a Bliss OS Image</source>
        <translation>Escolher imagem do Bliss OS</translation>
    </message>
    <message>
        <source>ISO images (*.iso *.ISO)</source>
        <translation>Imagens ISO (*.iso *.ISO)</translation>
    </message>
    <message>
        <source>droid4linux is installed</source>
        <translation>droid4linux instalado</translation>
    </message>
    <message>
        <source>Change image or reinstall…</source>
        <translation>Alterar imagem ou reinstalar…</translation>
    </message>
    <message>
        <source>Checking GitHub for updates…</source>
        <translation>Buscando atualizações no GitHub…</translation>
    </message>
    <message>
        <source>Check Now</source>
        <translation>Verificar agora</translation>
    </message>
    <message>
        <source>Open manager</source>
        <translation>Abrir gerenciador</translation>
    </message>
    <message>
        <source>Installing droid4linux…</source>
        <translation>Instalando droid4linux…</translation>
    </message>
    <message>
        <source>Preparing…</source>
        <translation>Preparando…</translation>
    </message>
    <message>
        <source>Cancel</source>
        <translation>Cancelar</translation>
    </message>
    <message>
        <source>System ready</source>
        <translation>Sistema pronto</translation>
    </message>
    <message>
        <source>System requirements not met</source>
        <translation>Requisitos não atendidos</translation>
    </message>
    <message>
        <source>RAM, CPU and graphics are configured later in the instance manager.</source>
        <translation>Ajuste a memória, o processador e os gráficos no gerenciador de instâncias.</translation>
    </message>
    <message>
        <source>Resolve the failed checks and click Recheck. Open Details for instructions.</source>
        <translation>Veja as instruções em Detalhes, corrija os problemas e verifique de novo.</translation>
    </message>
    <message>
        <source>Updating droid4linux…</source>
        <translation>Atualizando droid4linux…</translation>
    </message>
    <message>
        <source>Cancelled</source>
        <translation>Cancelado</translation>
    </message>
    <message>
        <source>Something went wrong</source>
        <translation>Algo deu errado</translation>
    </message>
    <message>
        <source>The operation was cancelled.</source>
        <translation>A operação foi cancelada.</translation>
    </message>
    <message>
        <source>Update complete</source>
        <translation>Atualização concluída</translation>
    </message>
    <message>
        <source>Installation complete</source>
        <translation>Instalação concluída</translation>
    </message>
    <message>
        <source>

Open the manager and choose Install Android to keep your apps and files. Live sessions discard changes when closed.</source>
        <translation>

Abra o gerenciador e escolha Instalar Android para manter seus apps e arquivos. Sessões Live descartam as alterações ao encerrar.</translation>
    </message>
    <message>
        <source> is ready</source>
        <translation> está pronto</translation>
    </message>
    <message>
        <source>Adjust hardware in the manager and map keys in the player.</source>
        <translation>Ajuste o hardware no gerenciador e mapeie teclas na janela do Android.</translation>
    </message>
    <message>
        <source>Check Again</source>
        <translation>Verificar de novo</translation>
    </message>
    <message>
        <source>Looking for the latest droid4linux release.</source>
        <translation>Buscando a versão mais recente do droid4linux.</translation>
    </message>
    <message>
        <source>Update check failed</source>
        <translation>Falha ao verificar atualizações</translation>
    </message>
    <message>
        <source>Try Again</source>
        <translation>Tentar novamente</translation>
    </message>
    <message>
        <source>Update available · v</source>
        <translation>Atualização disponível · v</translation>
    </message>
    <message>
        <source>Installed v</source>
        <translation>Versão instalada v</translation>
    </message>
    <message>
        <source>. Download the latest release from GitHub.</source>
        <translation>. Baixe a versão mais recente no GitHub.</translation>
    </message>
    <message>
        <source>Update to v</source>
        <translation>Atualizar para v</translation>
    </message>
    <message>
        <source>droid4linux is up to date</source>
        <translation>droid4linux está atualizado</translation>
    </message>
    <message>
        <source> · Checked GitHub for the latest release.</source>
        <translation> · GitHub consultado.</translation>
    </message>
    <message>
        <source> is installed</source>
        <translation> está instalado</translation>
    </message>
    <message>
        <source>Managed image</source>
        <translation>Imagem gerenciada</translation>
    </message>
    <message>
        <source> · Automatic updates on</source>
        <translation> · Atualizações automáticas ativadas</translation>
    </message>
    <message>
        <source> · Automatic updates off</source>
        <translation> · Atualizações automáticas desativadas</translation>
    </message>
    <message>
        <source>Reinstall</source>
        <translation>Reinstalar</translation>
    </message>
    <message>
        <source>Could not start droid4linux.</source>
        <translation>Não foi possível iniciar o droid4linux.</translation>
    </message>
    <message>
        <source>/dev/kvm unavailable</source>
        <translation>/dev/kvm indisponível</translation>
    </message>
    <message>
        <source> failed. </source>
        <translation> falhou. </translation>
    </message>
    <message>
        <source>No managed installation found.</source>
        <translation>Nenhuma instalação gerenciada encontrada.</translation>
    </message>
    <message>
        <source>Close the manager and all players before uninstalling.</source>
        <translation>Feche o gerenciador e todas as janelas do emulador antes de desinstalar.</translation>
    </message>
    <message>
        <source>Could not remove %1.</source>
        <translation>Não foi possível remover %1.</translation>
    </message>
    <message>
        <source>Uninstalled. Images, instances and disks were kept in %1.</source>
        <translation>Desinstalação concluída. Imagens, instâncias e discos foram mantidos em %1.</translation>
    </message>
    <message>
        <source>Uninstalled droid4linux and removed its images, instances and disks.</source>
        <translation>O droid4linux foi desinstalado e suas imagens, instâncias e discos foram removidos.</translation>
    </message>
    <message>
        <source>Keep images, instances and disks when uninstalling (default).</source>
        <translation>Manter imagens, instâncias e discos na desinstalação (padrão).</translation>
    </message>
    <message>
        <source>Permanently delete managed images, instances and disks when uninstalling.</source>
        <translation>Excluir permanentemente as imagens, instâncias e discos gerenciados ao desinstalar.</translation>
    </message>
    <message>
        <source>Uninstall…</source>
        <translation>Desinstalar…</translation>
    </message>
    <message>
        <source>Uninstall droid4linux and remove its menu entries?</source>
        <translation>Desinstalar o droid4linux e remover seus atalhos do menu?</translation>
    </message>
    <message>
        <source>Keep Android images, instances, disks and snapshots</source>
        <translation>Manter imagens do Android, instâncias, discos e pontos salvos</translation>
    </message>
    <message>
        <source>Uninstall</source>
        <translation>Desinstalar</translation>
    </message>
    <message>
        <source>Your Android data will be available when you reinstall.</source>
        <translation>Seus dados do Android estarão disponíveis ao reinstalar.</translation>
    </message>
    <message>
        <source>All managed Android apps, files, disks and snapshots will be permanently deleted.</source>
        <translation>Todos os apps, arquivos, discos e pontos salvos do Android gerenciados pelo programa serão excluídos permanentemente.</translation>
    </message>
    <message>
        <source>Uninstall and delete data</source>
        <translation>Desinstalar e excluir dados</translation>
    </message>
    <message>
        <source>diagnose, plan, components, image, install, update, launch, status or uninstall</source>
        <translation>diagnose, plan, components, image, install, update, launch, status ou uninstall</translation>
    </message>
    <message>
        <source>Guest CPU count (1–16, default: recommended).</source>
        <translation>Núcleos da máquina virtual (1–16, padrão recomendado).</translation>
    </message>
    <message>
        <source>Unsupported distribution. See the installation guide.</source>
        <translation>Distribuição não reconhecida. Consulte o guia de instalação.</translation>
    </message>
    <message>
        <source>Install Linux components…</source>
        <translation>Instalar componentes do Linux…</translation>
    </message>
    <message>
        <source>Install these packages with your distribution's package manager? This may also install or update dependencies.</source>
        <translation>Instalar estes pacotes pelo gerenciador da sua distribuição? Outras dependências também poderão ser instaladas ou atualizadas.</translation>
    </message>
    <message>
        <source>Installing components…</source>
        <translation>Instalando componentes…</translation>
    </message>
    <message>
        <source>Installation failed or cancelled. Try the components command in a terminal.</source>
        <translation>Instalação cancelada ou com erro. Tente o comando components no terminal.</translation>
    </message>
    <message>
        <source>Start with half of your logical CPUs, up to four. The VM accepts 1–16 vCPUs.</source>
        <translation>Comece com metade dos processadores lógicos, até quatro. A máquina virtual aceita de 1 a 16 núcleos.</translation>
    </message>
    <message>
        <source>Enable X11 or XWayland for the integrated player.</source>
        <translation>Ative o X11 ou o XWayland para usar o player integrado.</translation>
    </message>
    <message>
        <source>Install QEMU tools and e2fsprogs to create Android disks.</source>
        <translation>Instale as ferramentas do QEMU e o e2fsprogs para criar discos do Android.</translation>
    </message>
    <message>
        <source>Recommended: --memory %1 --cores %2 --graphics virgl</source>
        <translation>Recomendado: --memory %1 --cores %2 --graphics virgl</translation>
    </message>
</context>
</TS>
