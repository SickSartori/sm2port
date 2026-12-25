#include "pc/launcher_ui.h"

#include <d3d11.h>
#include <d3dcompiler.h>
#include <dxgi1_6.h>
#include <shellapi.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <xinput.h>

#include <SDL3/SDL.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <functional>
#include <iterator>
#include <memory>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "../../res/launcher_resources.h"
#include "backends/imgui_impl_dx11.h"
#include "backends/imgui_impl_win32.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "pc/crash_report.h"
#include "pc/game_pause.h"
#include "pc/gamepad.h"
#include "pc/hero_skins.h"
#include "pc/input_hle.h"
#include "pc/keyboard_bindings.h"
#include "pc/launcher_music.h"
#include "pc/launcher_web.h"
#include "pc/log.h"
#include "pc/nv2a.h"
#include "pc/other_saves.h"
#include "pc/paths.h"
#include "pc/renderer_d3d11.h"
#include "pc/restart_codes.h"
#include "pc/settings.h"
#include "pc/update_check.h"
#include "pc/update_install.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

#ifndef SM2PORT_VERSION
#define SM2PORT_VERSION "0.0.0"
#endif

namespace xport::pc {
namespace {

using Microsoft::WRL::ComPtr;

constexpr char kRepository[] = "SickSartori/sm2port";

// --- texts: the launcher speaks Windows' language (Italian, Portuguese, Spanish, else English) ---

struct Texts {
    const char *play, *settings, *controls, *about, *quit;
    const char *ready, *ready_lead, *disc_ok, *disc_none, *disc_none_sub, *change, *choose_iso;
    const char *pad_on, *pad_on_sub, *pad_off, *pad_off_sub, *edit;
    const char *tab_game, *tab_display, *tab_graphics, *tab_effects, *tab_audio, *tab_mouse;
    const char *game_language, *game_language_sub, *like_windows, *fps, *fps_sub, *volume, *music_volume, *music_volume_sub;
    const char *aspect, *aspect_sub, *window_mode, *window_mode_sub, *windowed, *fullscreen;
    const char *quality, *quality_sub, *original, *balanced, *high, *custom, *scale, *scale_sub;
    const char *anisotropy, *gpu_vertices, *gpu_vertices_sub, *effects, *effects_sub, *on, *off;
    const char *sharpen, *bloom, *bloom_threshold, *saturation, *contrast, *vignette, *occlusion, *occlusion_radius;
    const char *defaults, *controls_lead, *press_key, *reset_keys, *system_keys, *full_screen_key, *effects_key, *launcher_keys, *pads_note;
    const char *about_lead, *checking, *up_to_date, *update_found, *update_sub, *open, *logs, *logs_sub, *report, *report_sub, *update_to,
        *legal,
        *credits;
    const char *update_now, *update_install_sub, *update_browser_sub, *downloading, *update_failed;
    const char *update_title, *update_lead, *update_big, *update_install, *update_install_note, *update_browser_note,
        *update_page, *update_portable_note, *update_later, *update_progress, *update_ready, *update_install_small;
    const char *welcome, *welcome_lead, *next, *quality_title, *quality_lead;
    const char *bar_disc, *bar_disc_ok, *bar_disc_none, *bar_pad, *bar_pad_on, *bar_pad_off, *bar_version, *select, *back;
    const char *resume, *back_to_game, *paused, *paused_lead, *exit_game, *exit_lead, *exit_now, *next_start, *menu_key;
    const char *fps_counter, *fps_counter_sub, *background_pause, *background_pause_sub, *resume_hint, *tabs_hint, *play_hint;
    const char *pad_keys, *pad_menu_keys, *pages_hint, *move_hint, *dpad, *enter_hint;
    const char *effects_style, *effects_style_sub, *enhanced, *original_effects, *custom_effects;
    const char *restart_needed, *restart_lead, *restart_now;
    const char *sharp_2d, *sharp_2d_sub, *sharp_textures, *sharp_textures_sub, *draw_distance, *draw_distance_sub;
    const char *crash_heading, *crash_sub, *crash_button, *crash_link;
    const char *move_heading, *move_sub, *move_failed, *move_button;
    const char *move_title, *move_lead, *move_now, *move_later;
    const char *time_of_day, *time_of_day_sub, *time_game, *dawn, *day, *sunset, *night;
    const char *hud_aspect, *hud_aspect_sub, *field_of_view, *field_of_view_sub,
        *letterbox, *letterbox_sub, *motion_blur, *motion_blur_sub, *hide_hud_key;
    const char *keyboard_keys, *pc_keys, *pad_tab, *group_move, *group_camera, *group_actions, *group_menu,
        *pad_lead, *press_pad, *reset_pad;
    const char *back_to_launcher, *back_to_launcher_sub, *back_to_launcher_button, *menu_launcher;
    const char *saves_title, *saves_lead, *saves_backup_note, *saves_there, *saves_here, *saves_use, *saves_keep, *saves_failed;
    const char *saves_copy, *saves_copy_button, *saves_copied, *saves_restore, *saves_restore_sub, *saves_choose, *saves_restored;
    const char *support, *support_sub;
    const char *mouse_look, *mouse_look_sub, *mouse_speed, *mouse_speed_sub, *mouse_invert, *mouse_invert_sub;
    const char *camera_back, *camera_back_sub, *camera_back_now, *camera_back_after, *camera_back_never;
    const char *vsync, *vsync_sub;
    const char *upscaling, *upscaling_sub, *upscaling_checking, *upscaling_missing, *profile, *profile_sub, *profile_dlaa,
        *profile_quality, *profile_balanced, *profile_performance;
    const char *rumble, *rumble_sub;
    const char *gamma, *gamma_sub, *brightness, *brightness_sub;
    const char *auto_config, *auto_apply, *auto_done, *sharp_short, *fps_screen, *supersampling, *your_pc;
};

const Texts kEnglish = {
    "PLAY", "SETTINGS", "CONTROLS", "ABOUT", "QUIT",
    "READY TO SWING", "New York is waiting.", "Disc verified",
    "No disc chosen", "Choose the ISO image of your Xbox copy (Italy, Europe or World).", "Change", "Choose the ISO",
    "Controller connected", "Xbox, PlayStation and other pads", "No controller", "The keyboard works too", "Edit",
    "Game", "Display", "Graphics", "Effects", "Audio", "Mouse",
    "Game language", "The game's text and speech", "Like Windows", "Frames per second", "60 is smoother; 30 like the Xbox; 120 for a fast processor",
    "Game volume", "Launcher music", "This screen's background music; 0 turns it off",
    "Aspect ratio", "16:9 is the game's own widescreen mode; 21:9 fills a wider screen", "Window mode", "Full screen has no border, so Alt+Tab is instant; Alt+Enter or F11 while playing",
    "Window", "Full screen",
    "Quality", "Sets filtering and effects together", "Original", "Balanced", "High", "Custom",
    "Internal resolution", "Smoother edges, more graphics card work",
    "Anisotropic filtering", "Vertices on the graphics card", "Faster; off only for troubleshooting",
    "Modern effects", "Bloom, sharpening, colour and shading (F10 while playing)", "On", "Off",
    "Sharpening", "Light glow", "Glow threshold", "Saturation", "Contrast", "Vignette", "Ambient occlusion",
    "Occlusion size",
    "Restore defaults", "A controller is recommended. Choose the keyboard keys, or move the controller's buttons around.", "Key? Esc cancels",
    "Restore keys", "PC KEYS", "Full screen on and off", "Modern effects on and off", "Menus: move, select, back",
    "PlayStation, Switch and most other pads work too, with the buttons in the Xbox positions.",
    "Unofficial native Windows port. No game files included: you need your own copy.", "Looking for updates...",
    "This is the latest version", "Version %s is available", "Opens the release page; nothing downloads by itself",
    "Open", "Log folder", "For bug reports, attach sm2port.log", "Report a problem",
    "The form on GitHub, already filled in, and the log to attach", "Update to %s",
    "Spider-Man is a trademark of Marvel; the game belongs to Activision. This project is not affiliated with them.",
    "Licences, credits and how to contribute: on GitHub",
    "Update", "Downloads and checks the installer; then you start it with one click",
    "Your browser downloads the installer; open it to update", "Downloading the update...",
    "The update could not be downloaded or checked",
    "NEW VERSION", "sm2port %s is out. What is new:", "UPDATE", "INSTALL",
    "The launcher closes and the installer opens. Your saves and settings stay.",
    "Your browser downloads the installer: open it and it replaces this version. Your saves and settings stay.",
    "OPEN THE PAGE", "This copy is portable: download the new version from the release page.",
    "Later", "%.1f of %.1f MB", "Update ready", "Install",
    "WELCOME", "You need your own copy: a disc image (ISO) of the Xbox Spider-Man 2 (Italy, Europe in French, German or Spanish, or World).",
    "NEXT", "QUALITY", "You can change it any time in the settings.",
    "Disc", "Xbox", "none", "Controller", "connected", "not connected", "Version", "Select", "Back",
    "RESUME", "BACK TO GAME", "PAUSED", "The game is paused. F1 or Esc takes you back.", "EXIT GAME",
    "Progress since the last save will be lost.", "EXIT", "Applies the next time the game starts", "In-game menu",
    "Frame counter", "In a corner while playing", "Pause in the background",
    "Opens the menu when you switch windows", "Resume", "Tabs", "Play",
    "D-pad \xC2\xB7 A \xC2\xB7 B \xC2\xB7 LB RB \xC2\xB7 Start", "Controller: move, select, back, tabs, play", "Pages", "Move", "D-pad",
    "Move \xC2\xB7 right: into the page",
    "Effects style", "Original: the picture as on the Xbox. Enhanced: glow, sharpening, colour and shading", "Enhanced", "Original",
    "Custom",
    "Restart needed", "For the changes that apply at start; unsaved progress is lost", "Restart now",
    "Sharp HUD pictures", "Icons and letters of the HUD enlarged with clean edges",
    "Sharp textures", "Streets, buildings and people from close: enlarged with clean edges (more graphics memory)",
    "Draw distance", "How far cars, pedestrians and detailed buildings are drawn: 100% is the game's own",
    "The game crashed last time", "sm2port-crash-report.zip is ready to attach to a report", "Report", "Report the crash",
    "You have files from an earlier version", "Move your saves and settings to Documents\\sm2port",
    "Could not move them: close what uses them, then try again", "Move",
    "Move your files", "Your saves and settings from an earlier version are in a hidden folder. Move them to Documents\\sm2port, where they are easy to find and copy. Until you do, the game keeps using them where they are.", "Move now", "Later",
    "Time of day", "The sky stays at the chosen hour; Game keeps its own clock", "Game", "Dawn", "Day", "Sunset", "Night",
    "Round HUD in 16:9", "The health ring keeps its shape instead of stretching", "Field of view",
    "100% is the game's own; more shows more around Spider-Man",
    "Black bars in cutscenes", "Those of the scenes made with the game's engine; the films keep theirs",
    "Motion blur", "The game's blur over the whole picture in fast moves and attacks",
    "HUD hidden and shown again (photos)",
    "Keyboard", "PC keys", "Controller", "MOVEMENT", "CAMERA", "ACTIONS", "MENU AND D-PAD",
    "Each button of the game comes from the button of your controller shown on the right: choose it to change it.",
    "Press a button \xC2\xB7 Esc cancels", "Restore buttons",
    "BACK TO THE LAUNCHER",
    "The game closes and the launcher opens again, as at the start: every setting and the disc can be changed there. Progress since the last save is lost.",
    "OPEN THE LAUNCHER", "LAUNCHER",
    "Saves found", "Your saves from before are in another folder, and the game does not see them from here. Copy them here to go on from where you were; the other folder stays as it is.",
    "The saves already here are kept in the saves_backup folder.", "Last played there", "Last played here",
    "Copy my saves", "Go on without them", "They could not be copied: close what uses them and try again.",
    "Back up your saves", "Back up", "Backup %s made", "Restore a backup", "The current ones become a backup", "Choose", "Backup %s restored",
    "Support the project", "Free, and always will be. A thank-you keeps it going.",
    "Mouse look", "The mouse moves the camera", "Mouse speed", "How fast the camera turns with the mouse",
    "Invert up and down", "Moving the mouse up looks down",
    "Camera goes back", "Behind Spider-Man by itself, after the mouse stops", "At once", "After %g s", "Never",
    "VSync", "On: the picture never tears, but a slow PC may skip frames",
    "Upscaling", "NVIDIA DLSS: the game drawn smaller and made sharp at your screen's size", "Checking whether this graphics card has DLSS...",
    "DLSS needs an NVIDIA RTX graphics card and its driver", "Profile", "Drawn at %dp, brought to %dp", "Native (DLAA)", "Quality",
    "Balanced", "Performance",
    "Controller rumble", "How strongly the controllers rumble: 100% is the game's own, 0 turns it off",
    "Gamma", "The 3D scene only, with the modern effects on or off: more is lighter", "Brightness",
    "The 3D scene only: more lifts the dark parts, less darkens it",
    "Automatic setup", "Apply", "Set for this PC: %s", "sharp textures", "Your screen runs at %d Hz: %d recommended",
    "supersampling", "Your PC",
};

const Texts kItalian = {
    "GIOCA", "IMPOSTAZIONI", "CONTROLLI", "INFO", "ESCI",
    "PRONTO ALL'AZIONE", "New York ti aspetta.", "Disco verificato",
    "Nessun disco scelto", "Scegli l'immagine ISO della tua copia Xbox (Italia, Europa o World).", "Cambia", "Scegli l'ISO",
    "Controller collegato", "Controller Xbox, PlayStation e altri", "Nessun controller", "Anche la tastiera funziona", "Modifica",
    "Gioco", "Schermo", "Grafica", "Effetti", "Audio", "Mouse",
    "Lingua del gioco", "Testi e voci del gioco", "Come Windows", "Fotogrammi al secondo",
    "60 \xC3\xA8 pi\xC3\xB9 fluido; 30 come l'Xbox; 120 per un processore veloce", "Volume del gioco", "Musica del launcher",
    "La musica di sottofondo di questa schermata; 0 la spegne",
    "Formato", "16:9 \xC3\xA8 la modalit\xC3\xA0 panoramica del gioco; 21:9 riempie uno schermo pi\xC3\xB9 largo", "Modalit\xC3\xA0 finestra",
    "Lo schermo intero \xC3\xA8 senza bordi, Alt+Tab \xC3\xA8 immediato; Alt+Invio o F11 durante il gioco", "Finestra", "Schermo intero",
    "Qualit\xC3\xA0", "Imposta insieme filtri ed effetti", "Originale", "Bilanciata", "Alta",
    "Personalizzata", "Risoluzione interna", "Bordi pi\xC3\xB9 lisci, pi\xC3\xB9 lavoro per la scheda video",
    "Filtro anisotropico", "Vertici sulla scheda video", "Pi\xC3\xB9 veloce; da spegnere solo in caso di problemi",
    "Effetti moderni", "Bagliore, nitidezza, colori e ombreggiatura (F10 durante il gioco)", "S\xC3\xAC", "No",
    "Nitidezza", "Bagliore delle luci", "Soglia del bagliore", "Saturazione", "Contrasto", "Vignettatura",
    "Ombreggiatura ambientale", "Ampiezza dell'ombreggiatura",
    "Valori predefiniti", "Consigliato: un controller. Qui scegli i tasti della tastiera o sposti i tasti del controller.",
    "Tasto? Esc annulla", "Tasti predefiniti", "TASTI DEL PC", "Schermo intero s\xC3\xAC/no", "Effetti moderni s\xC3\xAC/no",
    "Menu: muoversi, scegliere, tornare",
    "Controller PlayStation, Switch e quasi tutti gli altri funzionano, con i tasti nelle posizioni Xbox.",
    "Port nativo non ufficiale per Windows. Nessun file del gioco incluso: serve la tua copia.",
    "Cerco aggiornamenti...", "Questa \xC3\xA8 l'ultima versione", "\xC3\x88 disponibile la versione %s",
    "Apre la pagina della versione; niente si scarica da solo", "Apri", "Cartella dei log",
    "Per segnalare un problema allega sm2port.log", "Segnala un problema",
    "Il modulo su GitHub, già compilato, e il log da allegare", "Aggiorna alla %s",
    "Spider-Man \xC3\xA8 un marchio Marvel; il gioco appartiene ad Activision. Progetto non affiliato.",
    "Licenze, crediti e come contribuire: su GitHub",
    "Aggiorna", "Scarica e verifica l'installer, poi lo avvii con un clic",
    "Il browser scarica l'installer: aprilo per aggiornare", "Scarico l'aggiornamento...",
    "Non \xC3\xA8 stato possibile scaricare o verificare l'aggiornamento",
    "NUOVA VERSIONE", "\xC3\x88 uscito sm2port %s. Le novit\xC3\xA0:", "AGGIORNA", "INSTALLA",
    "Il launcher si chiude e si apre l'installer. Salvataggi e impostazioni restano.",
    "Il browser scarica l'installer: aprilo e sostituisce questa versione. Salvataggi e impostazioni restano.",
    "APRI LA PAGINA", "Questa copia \xC3\xA8 portatile: scarica la nuova versione dalla pagina della release.",
    "Pi\xC3\xB9 tardi", "%.1f di %.1f MB", "Aggiornamento pronto", "Installa",
    "BENVENUTO",
    "Per giocare serve la tua copia: l'immagine ISO del disco Xbox di Spider-Man 2 (Italia, Europa in francese, tedesco o spagnolo, oppure World).",
    "AVANTI", "QUALIT\xC3\x80", "Potrai cambiarla quando vuoi nelle impostazioni.",
    "Disco", "Xbox", "nessuno", "Controller", "collegato", "non collegato", "Versione", "Seleziona",
    "Indietro",
    "RIPRENDI", "TORNA AL GIOCO", "IN PAUSA", "Il gioco \xC3\xA8 in pausa. F1 o Esc per tornare.", "ESCI DAL GIOCO",
    "I progressi dall'ultimo salvataggio andranno persi.", "ESCI", "Vale dal prossimo avvio del gioco", "Menu in gioco",
    "Contatore FPS", "In un angolo durante il gioco", "Pausa in secondo piano",
    "Apre il menu se cambi finestra", "Riprendi", "Schede", "Gioca",
    "Croce \xC2\xB7 A \xC2\xB7 B \xC2\xB7 LB RB \xC2\xB7 Start", "Controller: muoversi, scegliere, tornare, schede, gioca", "Pagine", "Muovi",
    "Croce", "Muovi \xC2\xB7 destra: nella pagina",
    "Stile degli effetti", "Originale: l'immagine come sull'Xbox. Migliorato: bagliore, nitidezza, colore e ombreggiatura",
    "Migliorato", "Originale", "Personalizzato",
    "Riavvio necessario", "Per le modifiche che valgono all'avvio; i progressi non salvati si perdono", "Riavvia ora",
    "Immagini dell'HUD nitide", "Icone e lettere dell'HUD ingrandite con bordi puliti",
    "Texture nitide", "Strade, edifici e persone da vicino: ingranditi con bordi puliti (pi\xC3\xB9 memoria grafica)",
    "Distanza visiva", "Fin dove si vedono auto, pedoni ed edifici dettagliati: 100% \xC3\xA8 quella del gioco",
    "L'ultima volta il gioco si \xC3\xA8 chiuso per un errore", "sm2port-crash-report.zip \xC3\xA8 pronto da allegare alla segnalazione", "Segnala", "Segnala il crash",
    "Hai file di una versione precedente", "Sposta salvataggi e impostazioni in Documenti\\sm2port",
    "Spostamento non riuscito: chiudi ci\xC3\xB2 che li usa e riprova", "Sposta",
    "Sposta i tuoi file", "I salvataggi e le impostazioni di una versione precedente sono in una cartella nascosta. Spostali in Documenti\\sm2port, dove sono facili da trovare e copiare. Finch\xC3\xA9 non lo fai, il gioco continua a usarli dove sono.", "Sposta ora", "Pi\xC3\xB9 tardi",
    "Ora del giorno", "Il cielo resta all'ora scelta; Gioco lascia il suo orologio", "Gioco", "Alba", "Giorno", "Tramonto", "Notte",
    "HUD tondo in 16:9", "L'anello della vita resta tondo invece di allargarsi", "Campo visivo",
    "100% \xC3\xA8 quello del gioco; di pi\xC3\xB9 mostra pi\xC3\xB9 cose attorno a Spider-Man",
    "Bande nere nelle scene", "Quelle delle scene fatte col motore del gioco; i filmati tengono le loro",
    "Sfocatura di movimento", "Quella del gioco su tutta l'immagine nei movimenti veloci e negli attacchi", "Nasconde e rimostra l'HUD (foto)",
    "Tastiera", "Tasti del PC", "Controller", "MOVIMENTO", "TELECAMERA", "AZIONI", "MENU E CROCE",
    "Ogni tasto del gioco viene dal tasto del tuo controller mostrato a destra: sceglilo per cambiarlo.",
    "Premi un tasto \xC2\xB7 Esc annulla", "Tasti predefiniti",
    "TORNA AL LAUNCHER",
    "Il gioco si chiude e si riapre il launcher, come all'avvio: l\xC3\xAC si cambiano tutte le impostazioni e il disco. I progressi dall'ultimo salvataggio andranno persi.",
    "APRI IL LAUNCHER", "LAUNCHER",
    "Salvataggi trovati", "I tuoi salvataggi di prima sono in un'altra cartella, e da qui il gioco non li vede. Copiali qui per continuare da dove eri; l'altra cartella resta com'\xC3\xA8.",
    "I salvataggi gi\xC3\xA0 presenti qui vengono conservati nella cartella saves_backup.", "Ultima partita l\xC3\xAC", "Ultima partita qui",
    "Copia i miei salvataggi", "Continua senza", "Non \xC3\xA8 stato possibile copiarli: chiudi ci\xC3\xB2 che li usa e riprova.",
    "Copia dei salvataggi", "Copia", "Copia %s fatta", "Ripristina una copia", "Quelli attuali diventano una copia", "Scegli", "Copia %s ripristinata",
    "Sostieni il progetto", "Gratis, e lo rester\xC3\xA0. Un grazie lo fa andare avanti.",
    "Visuale col mouse", "Il mouse muove la telecamera", "Velocit\xC3\xA0 del mouse",
    "Quanto in fretta gira la telecamera col mouse",
    "Inverti su e gi\xC3\xB9", "Muovendo il mouse in su la telecamera guarda in gi\xC3\xB9",
    "La telecamera torna indietro", "Da sola dietro Spider-Man, quando il mouse si ferma", "Subito", "Dopo %g s", "Mai",
    "VSync", "Acceso: l'immagine non si taglia mai, ma su un PC lento pu\xC3\xB2 saltare dei fotogrammi",
    "Upscaling", "NVIDIA DLSS: il gioco disegnato pi\xC3\xB9 piccolo e reso nitido alla grandezza dello schermo",
    "Controllo se questa scheda video ha DLSS...", "DLSS richiede una scheda video NVIDIA RTX e il suo driver", "Profilo",
    "Disegnato a %dp, portato a %dp", "Nativo (DLAA)", "Qualit\xC3\xA0", "Bilanciato", "Prestazioni",
    "Vibrazione del controller", "Quanto vibrano i controller: 100% \xC3\xA8 quella del gioco, 0 la spegne",
    "Gamma", "Solo la scena 3D, con gli effetti moderni accesi o spenti: di pi\xC3\xB9 \xC3\xA8 pi\xC3\xB9 chiaro", "Luminosit\xC3\xA0",
    "Solo la scena 3D: di pi\xC3\xB9 schiarisce le parti scure, di meno scurisce",
    "Configurazione automatica", "Applica", "Impostato per questo PC: %s", "texture nitide",
    "Il tuo schermo va a %d Hz: consigliati %d", "supersampling", "Il tuo PC",
};

// Portuguese (Brazil). The game itself has no Portuguese: its own menus stay in English.
const Texts kPortuguese = {
    "JOGAR", "CONFIGURAÇÕES", "CONTROLES", "SOBRE", "SAIR",
    "PRONTO PARA BALANÇAR", "Nova York está esperando.", "Disco verificado",
    "Nenhum disco escolhido", "Escolha a imagem ISO da sua cópia de Xbox (Itália, Europa ou World).", "Trocar", "Escolher a ISO",
    "Controle conectado", "Xbox, PlayStation e outros controles", "Nenhum controle", "O teclado também funciona", "Editar",
    "Jogo", "Tela", "Gráficos", "Efeitos", "Áudio", "Mouse",
    "Idioma do jogo", "Textos e vozes do jogo (não há português)", "Como o Windows", "Quadros por segundo", "60 é mais fluido; 30 como no Xbox; 120 para um processador rápido",
    "Volume do jogo", "Música do launcher", "A música de fundo desta tela; 0 desliga",
    "Proporção", "16:9 é o modo widescreen do próprio jogo; 21:9 preenche uma tela mais larga", "Modo de janela", "A tela cheia é sem bordas, o Alt+Tab é imediato; Alt+Enter ou F11 durante o jogo",
    "Janela", "Tela cheia",
    "Qualidade", "Define filtros e efeitos de uma vez", "Original", "Equilibrada", "Alta", "Personalizada",
    "Resolução interna", "Bordas mais suaves, mais trabalho para a placa de vídeo",
    "Filtro anisotrópico", "Vértices na placa de vídeo", "Mais rápido; desligue só para resolver problemas",
    "Efeitos modernos", "Brilho, nitidez, cor e sombreamento (F10 durante o jogo)", "Sim", "Não",
    "Nitidez", "Brilho das luzes", "Limite do brilho", "Saturação", "Contraste", "Vinheta", "Oclusão de ambiente",
    "Tamanho da oclusão",
    "Restaurar padrões", "Um controle é recomendado. Escolha as teclas do teclado ou troque os botões do controle de lugar.", "Tecla? Esc cancela",
    "Restaurar teclas", "TECLAS DO PC", "Tela cheia sim/não", "Efeitos modernos sim/não", "Menus: mover, escolher, voltar",
    "Controles de PlayStation, Switch e quase todos os outros funcionam, com os botões nas posições do Xbox.",
    "Port nativo não oficial para Windows. Nenhum arquivo do jogo incluído: você precisa da sua cópia.", "Procurando atualizações...",
    "Esta é a versão mais recente", "A versão %s está disponível", "Abre a página da versão; nada é baixado sozinho",
    "Abrir", "Pasta de logs", "Para relatar um problema, anexe sm2port.log", "Relatar um problema",
    "O formulário no GitHub, já preenchido, e o log para anexar", "Atualizar para %s",
    "Spider-Man é uma marca da Marvel; o jogo pertence à Activision. Este projeto não tem ligação com elas.",
    "Licenças, créditos e como contribuir: no GitHub",
    "Atualizar", "Baixa e verifica o instalador; depois você o inicia com um clique",
    "O navegador baixa o instalador: abra-o para atualizar", "Baixando a atualização...",
    "Não foi possível baixar ou verificar a atualização",
    "NOVA VERSÃO", "Saiu o sm2port %s. As novidades:", "ATUALIZAR", "INSTALAR",
    "O launcher fecha e o instalador abre. Seus saves e configurações ficam.",
    "O navegador baixa o instalador: abra-o e ele substitui esta versão. Seus saves e configurações ficam.",
    "ABRIR A PÁGINA", "Esta cópia é portátil: baixe a nova versão na página da versão.",
    "Mais tarde", "%.1f de %.1f MB", "Atualização pronta", "Instalar",
    "BEM-VINDO", "Você precisa da sua cópia: uma imagem de disco (ISO) do Spider-Man 2 de Xbox (Itália, Europa em francês, alemão ou espanhol, ou World).",
    "AVANÇAR", "QUALIDADE", "Você pode mudar quando quiser nas configurações.",
    "Disco", "Xbox", "nenhum", "Controle", "conectado", "não conectado", "Versão", "Selecionar", "Voltar",
    "CONTINUAR", "VOLTAR AO JOGO", "PAUSADO", "O jogo está pausado. F1 ou Esc para voltar.", "SAIR DO JOGO",
    "O progresso desde o último save será perdido.", "SAIR", "Vale a partir do próximo início do jogo", "Menu do jogo",
    "Contador de FPS", "Num canto durante o jogo", "Pausar em segundo plano",
    "Abre o menu quando você troca de janela", "Continuar", "Abas", "Jogar",
    "Direcional \xC2\xB7 A \xC2\xB7 B \xC2\xB7 LB RB \xC2\xB7 Start", "Controle: mover, escolher, voltar, abas, jogar", "Páginas", "Mover", "Direcional",
    "Mover \xC2\xB7 direita: entrar na página",
    "Estilo dos efeitos", "Original: a imagem como no Xbox. Melhorado: brilho, nitidez, cor e sombreamento", "Melhorado", "Original",
    "Personalizado",
    "Reinício necessário", "Para as mudanças que valem no início; o progresso não salvo é perdido", "Reiniciar agora",
    "Imagens do HUD nítidas", "Ícones e letras do HUD ampliados com bordas limpas",
    "Texturas nítidas", "Ruas, prédios e pessoas de perto: ampliados com bordas limpas (mais memória gráfica)",
    "Distância de visão", "Até onde aparecem carros, pedestres e prédios detalhados: 100% é a do próprio jogo",
    "O jogo fechou com um erro da última vez", "sm2port-crash-report.zip está pronto para anexar a um relato", "Relatar", "Relatar o erro",
    "Você tem arquivos de uma versão anterior", "Mover seus saves e configurações para Documentos\\sm2port",
    "Não foi possível movê-los: feche o que os usa e tente de novo", "Mover",
    "Mover seus arquivos", "Seus saves e configurações de uma versão anterior estão numa pasta oculta. Mova-os para Documentos\\sm2port, onde é fácil encontrá-los e copiá-los. Até lá, o jogo continua a usá-los onde estão.", "Mover agora", "Mais tarde",
    "Hora do dia", "O céu fica na hora escolhida; Jogo deixa o relógio do jogo", "Jogo", "Amanhecer", "Dia", "Pôr do sol", "Noite",
    "HUD redondo em 16:9", "O anel da vida fica redondo em vez de esticar", "Campo de visão",
    "100% é o do próprio jogo; mais mostra mais coisas em volta do Homem-Aranha",
    "Faixas pretas nas cenas", "As das cenas feitas com o motor do jogo; os vídeos mantêm as suas",
    "Desfoque de movimento", "O do jogo sobre toda a imagem nos movimentos rápidos e nos ataques",
    "Esconde e mostra de novo o HUD (fotos)",
    "Teclado", "Teclas do PC", "Controle", "MOVIMENTO", "CÂMERA", "AÇÕES", "MENU E DIRECIONAL",
    "Cada botão do jogo vem do botão do seu controle mostrado à direita: escolha-o para trocá-lo.",
    "Aperte um botão \xC2\xB7 Esc cancela", "Restaurar botões",
    "VOLTAR AO LAUNCHER",
    "O jogo fecha e o launcher abre de novo, como no início: lá se mudam todas as configurações e o disco. O progresso desde o último save será perdido.",
    "ABRIR O LAUNCHER", "LAUNCHER",
    "Saves encontrados", "Seus saves de antes estão em outra pasta, e daqui o jogo não os vê. Copie-os para cá para continuar de onde parou; a outra pasta fica como está.",
    "Os saves que já estão aqui ficam guardados na pasta saves_backup.", "Último jogo lá", "Último jogo aqui",
    "Copiar meus saves", "Continuar sem eles", "Não foi possível copiá-los: feche o que os usa e tente de novo.",
    "Cópia dos saves", "Copiar", "Cópia %s feita", "Restaurar uma cópia", "Os atuais viram uma cópia", "Escolher", "Cópia %s restaurada",
    "Apoie o projeto", "Gratuito, e sempre será. Um obrigado o mantém vivo.",
    "C\xC3\xA2mera com o mouse", "O mouse move a c\xC3\xA2mera", "Velocidade do mouse",
    "Qu\xC3\xA3o r\xC3\xA1pido a c\xC3\xA2mera gira com o mouse",
    "Inverter cima e baixo", "Mover o mouse para cima olha para baixo",
    "A c\xC3\xA2mera volta", "Sozinha para tr\xC3\xA1s do Spider-Man, quando o mouse para", "Na hora", "Ap\xC3\xB3s %g s", "Nunca",
    "VSync", "Ligado: a imagem nunca se corta, mas um PC lento pode pular quadros",
    "Upscaling", "NVIDIA DLSS: o jogo desenhado menor e deixado nítido no tamanho da sua tela",
    "Verificando se esta placa de vídeo tem DLSS...", "O DLSS precisa de uma placa de vídeo NVIDIA RTX e do seu driver", "Perfil",
    "Desenhado em %dp, levado a %dp", "Nativo (DLAA)", "Qualidade", "Equilibrado", "Desempenho",
    "Vibração do controle", "O quanto os controles vibram: 100% é a do próprio jogo, 0 desliga",
    "Gama", "Só a cena 3D, com os efeitos modernos ligados ou desligados: mais é mais claro", "Brilho",
    "Só a cena 3D: mais clareia as partes escuras, menos escurece",
    "Configuração automática", "Aplicar", "Ajustado para este PC: %s", "texturas nítidas",
    "Sua tela vai a %d Hz: recomendado %d", "supersampling", "Seu PC",
};

const Texts kSpanish = {
    "JUGAR", "AJUSTES", "CONTROLES", "ACERCA DE", "SALIR",
    "LISTO PARA BALANCEARTE", "Nueva York te espera.", "Disco verificado",
    "Ningún disco elegido", "Elige la imagen ISO de tu copia de Xbox (Italia, Europa o World).", "Cambiar", "Elegir la ISO",
    "Mando conectado", "Mandos de Xbox, PlayStation y otros", "Ningún mando", "El teclado también funciona", "Editar",
    "Juego", "Pantalla", "Gráficos", "Efectos", "Audio", "Ratón",
    "Idioma del juego", "Textos y voces del juego", "Como Windows", "Fotogramas por segundo", "60 es más fluido; 30 como en Xbox; 120 para un procesador rápido",
    "Volumen del juego", "Música del launcher", "La música de fondo de esta pantalla; 0 la apaga",
    "Relación de aspecto", "16:9 es el modo panorámico del propio juego; 21:9 llena una pantalla más ancha", "Modo de ventana", "La pantalla completa es sin bordes, Alt+Tab es inmediato; Alt+Intro o F11 mientras juegas",
    "Ventana", "Pantalla completa",
    "Calidad", "Ajusta filtros y efectos a la vez", "Original", "Equilibrada", "Alta", "Personalizada",
    "Resolución interna", "Bordes más suaves, más trabajo para la tarjeta gráfica",
    "Filtro anisotrópico", "Vértices en la tarjeta gráfica", "Más rápido; apágalo solo para resolver problemas",
    "Efectos modernos", "Resplandor, nitidez, color y sombreado (F10 mientras juegas)", "Sí", "No",
    "Nitidez", "Resplandor de las luces", "Umbral del resplandor", "Saturación", "Contraste", "Viñeta", "Oclusión ambiental",
    "Tamaño de la oclusión",
    "Restaurar valores", "Se recomienda un mando. Elige las teclas del teclado o cambia de sitio los botones del mando.", "¿Tecla? Esc cancela",
    "Restaurar teclas", "TECLAS DEL PC", "Pantalla completa sí/no", "Efectos modernos sí/no", "Menús: moverse, elegir, volver",
    "Los mandos de PlayStation, Switch y casi todos los demás funcionan, con los botones en las posiciones de Xbox.",
    "Port nativo no oficial para Windows. No incluye archivos del juego: necesitas tu copia.", "Buscando actualizaciones...",
    "Esta es la última versión", "La versión %s está disponible", "Abre la página de la versión; nada se descarga solo",
    "Abrir", "Carpeta de registros", "Para informar de un problema, adjunta sm2port.log", "Informar de un problema",
    "El formulario en GitHub, ya rellenado, y el registro para adjuntar", "Actualizar a %s",
    "Spider-Man es una marca de Marvel; el juego pertenece a Activision. Este proyecto no está afiliado a ellas.",
    "Licencias, créditos y cómo contribuir: en GitHub",
    "Actualizar", "Descarga y comprueba el instalador; luego lo inicias con un clic",
    "El navegador descarga el instalador: ábrelo para actualizar", "Descargando la actualización...",
    "No se pudo descargar o comprobar la actualización",
    "NUEVA VERSIÓN", "Ha salido sm2port %s. Las novedades:", "ACTUALIZAR", "INSTALAR",
    "El launcher se cierra y se abre el instalador. Tus partidas y ajustes se quedan.",
    "El navegador descarga el instalador: ábrelo y sustituye esta versión. Tus partidas y ajustes se quedan.",
    "ABRIR LA PÁGINA", "Esta copia es portátil: descarga la nueva versión desde la página de la versión.",
    "Más tarde", "%.1f de %.1f MB", "Actualización lista", "Instalar",
    "BIENVENIDO", "Necesitas tu copia: una imagen de disco (ISO) de Spider-Man 2 de Xbox (Italia, Europa en francés, alemán o español, o World).",
    "SIGUIENTE", "CALIDAD", "Puedes cambiarla cuando quieras en los ajustes.",
    "Disco", "Xbox", "ninguno", "Mando", "conectado", "no conectado", "Versión", "Elegir", "Volver",
    "CONTINUAR", "VOLVER AL JUEGO", "EN PAUSA", "El juego está en pausa. F1 o Esc para volver.", "SALIR DEL JUEGO",
    "Se perderá el progreso desde la última partida guardada.", "SALIR", "Se aplica la próxima vez que empiece el juego", "Menú del juego",
    "Contador de FPS", "En una esquina mientras juegas", "Pausa en segundo plano",
    "Abre el menú cuando cambias de ventana", "Continuar", "Pestañas", "Jugar",
    "Cruceta \xC2\xB7 A \xC2\xB7 B \xC2\xB7 LB RB \xC2\xB7 Start", "Mando: moverse, elegir, volver, pestañas, jugar", "Páginas", "Mover", "Cruceta",
    "Mover \xC2\xB7 derecha: entrar en la página",
    "Estilo de los efectos", "Original: la imagen como en Xbox. Mejorado: resplandor, nitidez, color y sombreado", "Mejorado", "Original",
    "Personalizado",
    "Hace falta reiniciar", "Para los cambios que se aplican al empezar; se pierde el progreso no guardado", "Reiniciar ahora",
    "Imágenes del HUD nítidas", "Iconos y letras del HUD ampliados con bordes limpios",
    "Texturas nítidas", "Calles, edificios y personas de cerca: ampliados con bordes limpios (más memoria gráfica)",
    "Distancia de dibujado", "Hasta dónde se ven coches, peatones y edificios detallados: 100% es la del propio juego",
    "La última vez el juego se cerró por un error", "sm2port-crash-report.zip está listo para adjuntar a un informe", "Informar", "Informar del error",
    "Tienes archivos de una versión anterior", "Mover tus partidas y ajustes a Documentos\\sm2port",
    "No se pudieron mover: cierra lo que los usa y vuelve a intentarlo", "Mover",
    "Mover tus archivos", "Tus partidas y ajustes de una versión anterior están en una carpeta oculta. Muévelos a Documentos\\sm2port, donde es fácil encontrarlos y copiarlos. Hasta entonces, el juego sigue usándolos donde están.", "Mover ahora", "Más tarde",
    "Hora del día", "El cielo se queda en la hora elegida; Juego deja el reloj del juego", "Juego", "Amanecer", "Día", "Atardecer", "Noche",
    "HUD redondo en 16:9", "El anillo de la vida se queda redondo en vez de estirarse", "Campo de visión",
    "100% es el del propio juego; más muestra más cosas alrededor de Spider-Man",
    "Bandas negras en las escenas", "Las de las escenas hechas con el motor del juego; los vídeos mantienen las suyas",
    "Desenfoque de movimiento", "El del juego sobre toda la imagen en los movimientos rápidos y los ataques",
    "Oculta y vuelve a mostrar el HUD (fotos)",
    "Teclado", "Teclas del PC", "Mando", "MOVIMIENTO", "CÁMARA", "ACCIONES", "MENÚ Y CRUCETA",
    "Cada botón del juego viene del botón de tu mando que se muestra a la derecha: elígelo para cambiarlo.",
    "Pulsa un botón \xC2\xB7 Esc cancela", "Restaurar botones",
    "VOLVER AL LAUNCHER",
    "El juego se cierra y el launcher se abre de nuevo, como al empezar: allí se cambian todos los ajustes y el disco. Se perderá el progreso desde la última partida guardada.",
    "ABRIR EL LAUNCHER", "LAUNCHER",
    "Partidas encontradas", "Tus partidas de antes están en otra carpeta, y desde aquí el juego no las ve. Cópialas aquí para seguir donde lo dejaste; la otra carpeta se queda como está.",
    "Las partidas que ya están aquí se conservan en la carpeta saves_backup.", "Última partida allí", "Última partida aquí",
    "Copiar mis partidas", "Seguir sin ellas", "No se pudieron copiar: cierra lo que las usa y vuelve a intentarlo.",
    "Copia de las partidas", "Copiar", "Copia %s hecha", "Restaurar una copia", "Las actuales pasan a ser una copia", "Elegir", "Copia %s restaurada",
    "Apoya el proyecto", "Gratis, y siempre lo será. Un gracias lo mantiene vivo.",
    "C\xC3\xA1mara con el rat\xC3\xB3n", "El rat\xC3\xB3n mueve la c\xC3\xA1mara", "Velocidad del rat\xC3\xB3n",
    "Lo r\xC3\xA1pido que gira la c\xC3\xA1mara con el rat\xC3\xB3n",
    "Invertir arriba y abajo", "Mover el rat\xC3\xB3n hacia arriba mira hacia abajo",
    "La c\xC3\xA1mara vuelve", "Sola detr\xC3\xA1s de Spider-Man, cuando el rat\xC3\xB3n se para", "Enseguida", "Tras %g s", "Nunca",
    "VSync", "Activado: la imagen nunca se corta, pero un PC lento puede saltarse fotogramas",
    "Escalado", "NVIDIA DLSS: el juego dibujado más pequeño y nítido al tamaño de tu pantalla",
    "Comprobando si esta tarjeta gráfica tiene DLSS...", "DLSS necesita una tarjeta gráfica NVIDIA RTX y su controlador", "Perfil",
    "Dibujado a %dp, llevado a %dp", "Nativo (DLAA)", "Calidad", "Equilibrado", "Rendimiento",
    "Vibración del mando", "Cuánto vibran los mandos: 100% es la del propio juego, 0 la apaga",
    "Gamma", "Solo la escena 3D, con los efectos modernos activados o no: más es más claro", "Brillo",
    "Solo la escena 3D: más aclara las partes oscuras, menos oscurece",
    "Configuración automática", "Aplicar", "Ajustado para este PC: %s", "texturas nítidas",
    "Tu pantalla va a %d Hz: se recomiendan %d", "supersampling", "Tu PC",
};

// The launcher's language: Windows', or SM2_LAUNCHER_LANGUAGE=en|it|pt|es for test screenshots.
const Texts& T() {
    static const Texts& texts = [] () -> const Texts& {
        char forced[8] = {};
        WORD language = PRIMARYLANGID(GetUserDefaultUILanguage());
        if (GetEnvironmentVariableA("SM2_LAUNCHER_LANGUAGE", forced, sizeof(forced))) {
            language = !std::strcmp(forced, "it") ? LANG_ITALIAN : !std::strcmp(forced, "pt") ? LANG_PORTUGUESE
                     : !std::strcmp(forced, "es") ? LANG_SPANISH : LANG_ENGLISH;
        }
        return language == LANG_ITALIAN ? kItalian : language == LANG_PORTUGUESE ? kPortuguese
             : language == LANG_SPANISH ? kSpanish : kEnglish;
    }();
    return texts;
}

// For the few texts kept in tables beside their item (keys, buttons): the one in the launcher's language.
const char* in_language(const char* english, const char* italian, const char* portuguese, const char* spanish) {
    const Texts& texts = T();
    return &texts == &kItalian ? italian : &texts == &kPortuguese ? portuguese : &texts == &kSpanish ? spanish : english;
}

// --- colours ---

constexpr ImU32 kRed = IM_COL32(227, 38, 47, 255), kRedDark = IM_COL32(158, 13, 21, 255);
constexpr ImU32 kInk = IM_COL32(242, 241, 238, 255), kDim = IM_COL32(163, 163, 168, 255);
constexpr ImU32 kGreen = IM_COL32(110, 227, 110, 255), kAmber = IM_COL32(255, 178, 30, 255);
constexpr ImU32 kChrome = IM_COL32(217, 218, 223, 255);

float g_alpha = 1;  // the current element's fade

// The launcher's widgets are invisible buttons drawn by hand; ImGui leaves those out of keyboard and controller
// navigation unless asked.
constexpr ImGuiButtonFlags kNavigable = ImGuiButtonFlags_EnableNav;

ImU32 fade(ImU32 colour, float alpha = 1) {
    const float a = static_cast<float>((colour >> IM_COL32_A_SHIFT) & 0xFF) * std::clamp(alpha * g_alpha, 0.0f, 1.0f);
    return (colour & ~IM_COL32_A_MASK) | (static_cast<ImU32>(a) << IM_COL32_A_SHIFT);
}
// Never inlined: in mc3port's Launcher::tabs, the same as here, the release's compiler (MSVC 14.44, x86) kept t on a stack
// aligned to 8 bytes and read it with an instruction that needs 16, so opening Settings crashed
// (tools/check_stack_alignment.ps1 looks for it).
__declspec(noinline) ImU32 mix(ImU32 a, ImU32 b, float t) {
    return ImGui::ColorConvertFloat4ToU32(ImLerp(ImGui::ColorConvertU32ToFloat4(a), ImGui::ColorConvertU32ToFloat4(b), t));
}
float ease_out(float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return 1 - (1 - t) * (1 - t) * (1 - t);
}

// Everything scales with the window, designed on 1600x900: by its height, unless the logo, the menu and the page's
// column (1230 design px side by side) need a smaller size to fit its width. Below 0.65 text would be too small to
// read: the window is never smaller than that needs, 800x585 (nv2a.cpp, WM_GETMINMAXINFO).
float launcher_scale(float width, float height) { return std::max(0.65f, std::min(width / 1230.0f, height / 900.0f)); }

// Any of keys pressed this frame (with key repeat).
bool key_pressed(std::initializer_list<ImGuiKey> keys) {
    for (const ImGuiKey key : keys) {
        if (ImGui::IsKeyPressed(key)) return true;
    }
    return false;
}

// Held keys repeat at a menu's pace (0.4 s, then every 0.15 s), not ImGui's 20 a second.
bool menu_key_pressed(std::initializer_list<ImGuiKey> keys) {
    for (const ImGuiKey key : keys) {
        if (ImGui::GetKeyPressedAmount(key, 0.4f, 0.15f) > 0) return true;
    }
    return false;
}

// --- shared state with the window thread ---

// ImGui's input queue is filled by the window thread. Recursive: ImGui's own calls (SetCapture on a click) send
// messages straight back into window_hook on the same thread.
std::recursive_mutex g_ui_mutex;
std::atomic<int> g_captured_key{0};    // the key pressed while rebinding (0: none)
std::atomic<bool> g_capturing{false};

bool window_hook(HWND window, UINT message, WPARAM wparam, LPARAM lparam, LRESULT* result) {
    if (g_capturing && (message == WM_KEYDOWN || message == WM_SYSKEYDOWN)) {
        g_captured_key = wparam == VK_ESCAPE ? -1 : key_from_message(wparam, lparam);  // Esc cancels
        g_capturing = false;
        *result = 0;
        return true;
    }
    std::lock_guard<std::recursive_mutex> lock(g_ui_mutex);
    if (ImGui::GetCurrentContext() && ImGui_ImplWin32_WndProcHandler(window, message, wparam, lparam)) {
        *result = 1;
        return true;
    }
    return false;
}

std::string key_name(int virtual_key) {
    // Short names for the keys Windows spells out at length ("BARRA SPAZIATRICE", "Freccia SINISTRA").
    switch (virtual_key) {
        case VK_UP: return "\xE2\x86\x91";
        case VK_DOWN: return "\xE2\x86\x93";
        case VK_LEFT: return "\xE2\x86\x90";
        case VK_RIGHT: return "\xE2\x86\x92";
        case VK_SPACE: return in_language("Space", "Spazio", "Espaço", "Espacio");
        case VK_RETURN: return in_language("Enter", "Invio", "Enter", "Intro");
        case VK_BACK: return "Backspace";
        case VK_ESCAPE: return "Esc";
        case VK_TAB: return "Tab";
        case VK_LBUTTON: return in_language("Mouse L", "Mouse sx", "Mouse esq.", "Ratón izq.");
        case VK_RBUTTON: return in_language("Mouse R", "Mouse dx", "Mouse dir.", "Ratón der.");
        case VK_MBUTTON: return in_language("Mouse M", "Mouse centro", "Mouse meio", "Ratón centro");
        case VK_LSHIFT: case VK_RSHIFT: return "Shift";
        case VK_LCONTROL: case VK_RCONTROL: return "Ctrl";
        default: break;
    }
    UINT scan = MapVirtualKeyW(static_cast<UINT>(virtual_key), MAPVK_VK_TO_VSC_EX);
    switch (virtual_key) {
        case VK_UP: case VK_DOWN: case VK_LEFT: case VK_RIGHT: case VK_INSERT: case VK_DELETE: case VK_HOME:
        case VK_END: case VK_PRIOR: case VK_NEXT: case VK_RCONTROL: case VK_RMENU: case VK_DIVIDE: case VK_NUMLOCK:
            scan |= 0x100;
            break;
        default: break;
    }
    wchar_t name[64] = {};
    const int length = GetKeyNameTextW(static_cast<LONG>(((scan & 0xFF) << 16) | ((scan & 0x100) ? (1 << 24) : 0)), name, 64);
    if (length <= 0) return "?";
    char utf8[192] = {};
    WideCharToMultiByte(CP_UTF8, 0, name, length, utf8, sizeof(utf8) - 1, nullptr, nullptr);
    return utf8;
}

// --- update check (background thread) ---

struct UpdateCheck {
    std::mutex mutex;
    int state = 0;  // 0 checking, 1 up to date, 2 newer found, 3 failed (shown as nothing)
    std::string version, url;
    std::string setup_url, sums_url;  // the release's installer and SHA256SUMS, if it has them
    bool can_install = false;         // this program is signed: a downloaded installer can be compared with it
    int download = 0;                 // 0 none, 1 downloading, 2 verified (the player installs it), 3 failed
    uint64_t received = 0, size = 0;  // of the installer, while it downloads
    std::atomic<bool> cancel{false};  // the launcher closes
    std::filesystem::path setup_file;
    std::vector<std::string> points;  // what is new, from the release's notes
};

// SM2_UPDATE_TEST=<version>: test runs of the update notice, as an installed copy of that version.
const char* update_test() {
    static char version[32] = {};
    static const bool set = GetEnvironmentVariableA("SM2_UPDATE_TEST", version, sizeof(version)) > 0;
    return set ? version : nullptr;
}

std::filesystem::path program_file() {
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    return exe;
}

std::string update_get(const std::string& url, const wchar_t* headers, unsigned long* status,
                       const std::function<bool(uint64_t, uint64_t)>& progress = nullptr) {
    const std::string version = SM2PORT_VERSION;
    const std::wstring agent = L"sm2port/" + std::wstring(version.begin(), version.end());
    return https_get(std::wstring(url.begin(), url.end()), agent.c_str(), headers, status, progress);
}

void check_for_updates(UpdateCheck* check) {
    const std::string latest = std::string("https://api.github.com/repos/") + kRepository + "/releases/latest";
    unsigned long status = 0;
    const std::string body = update_get(latest, L"Accept: application/vnd.github+json\r\n", &status);
    const std::string tag = json_text(body, "tag_name"), url = json_text(body, "html_url");
    const bool newer = !tag.empty() &&
                       version_numbers(tag) > version_numbers(update_test() ? update_test() : SM2PORT_VERSION);
    const bool can_install = newer && (update_test() || !file_publisher(program_file()).empty());
    std::lock_guard<std::mutex> lock(check->mutex);
    if (tag.empty()) {
        check->state = 3;
        log_line("launcher: update check: no answer (HTTP %lu)", status);
        return;
    }
    check->state = newer ? 2 : 1;
    check->version = tag;
    check->can_install = can_install;
    check->url = release_link(url, kRepository, "tag/") ? url : std::string("https://github.com/") + kRepository + "/releases";
    const std::string marker = "\"browser_download_url\":\"";
    for (size_t at = body.find(marker); at != std::string::npos; at = body.find(marker, at + 1)) {
        const size_t start = at + marker.size(), end = body.find('"', start);
        const std::string asset = body.substr(start, end - start);
        if (!release_link(asset, kRepository, "download/")) continue;
        if (asset.size() > 10 && asset.compare(asset.size() - 10, 10, "-setup.exe") == 0) check->setup_url = asset;
        if (asset.size() > 10 && asset.compare(asset.size() - 10, 10, "SHA256SUMS") == 0) check->sums_url = asset;
    }
    check->points = release_points(json_text(body, "body"), 6);
    log_line("launcher: latest release %s (%s)", tag.c_str(), newer ? "newer" : "not newer");
}

// Downloads the release's SHA256SUMS and installer. Only an installer whose hash the list has and whose signature is
// this program's publisher's is kept, in %TEMP%\sm2port-update, and the player starts it (install_update): sm2port
// never runs it by itself.
void download_update(UpdateCheck* check) {
    std::string setup_url, sums_url;
    {
        std::lock_guard<std::mutex> lock(check->mutex);
        setup_url = check->setup_url;
        sums_url = check->sums_url;
    }
    wchar_t temp[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, temp);
    const std::string name = setup_url.substr(setup_url.rfind('/') + 1);
    unsigned long sums_status = 0, setup_status = 0;
    const std::string sums = update_get(sums_url, nullptr, &sums_status);
    const std::string installer =
        sums.empty() ? std::string()
                     : update_get(setup_url, nullptr, &setup_status, [check](uint64_t received, uint64_t size) {
                           std::lock_guard<std::mutex> lock(check->mutex);
                           check->received = received, check->size = size;
                           return !check->cancel;
                       });
    const char* why = nullptr;
    const std::filesystem::path setup = save_installer(
        installer, sums, name, std::filesystem::path(temp) / "sm2port-update",
        [](const std::filesystem::path& file) { return same_publisher(file, program_file()); }, &why);
    if (why) {
        log_line("launcher: update %s refused: %s (HTTP %lu for SHA256SUMS, %lu for the installer)", name.c_str(), why,
                 sums_status, setup_status);
    } else {
        log_line("launcher: update %s downloaded and verified", name.c_str());
    }
    std::lock_guard<std::mutex> lock(check->mutex);
    check->download = why ? 3 : 2;
    check->setup_file = setup;
}

// --- the background: the disc's artwork, crossfading with a slow zoom, graded towards the game's menus ---

constexpr char kBackgroundShader[] = R"(
cbuffer Background : register(b0) {
    float4 a_rect;   // uv offset (xy) and scale (zw) of picture A
    float4 b_rect;
    float4 params;   // x: weight of B, y: 1 with pictures, z: time, w: screen aspect
};
Texture2D picture_a : register(t0);
Texture2D picture_b : register(t1);
SamplerState linear_clamp : register(s0);
struct Output { float4 position : SV_Position; float2 uv : TEXCOORD0; };
Output vs(uint id : SV_VertexID) {
    Output o;
    const float2 t = float2((id << 1) & 2, id & 2);
    o.position = float4(t * float2(2, -2) + float2(-1, 1), 0, 1);
    o.uv = t;
    return o;
}
float3 grade(float3 c) {
    const float luma = dot(c, float3(0.299, 0.587, 0.114));
    c = lerp(luma.xxx, c, 0.45);
    return saturate((c - 0.5) * 1.1 + 0.5) * 0.95;
}
float4 ps(Output i) : SV_Target {
    const float2 uv = i.uv;
    float3 c;
    if (params.y > 0.5) {
        const float3 a = grade(picture_a.Sample(linear_clamp, a_rect.xy + uv * a_rect.zw).rgb);
        const float3 b = grade(picture_b.Sample(linear_clamp, b_rect.xy + uv * b_rect.zw).rgb);
        c = lerp(a, b, params.x);
    } else {
        c = lerp(float3(0.03, 0.03, 0.035), float3(0.085, 0.08, 0.08), uv.y);
        const float2 d = (uv - float2(0.74, 0.86)) * float2(params.w, 1);
        c += float3(0.42, 0.035, 0.045) * exp(-dot(d, d) * 5.0) * (0.85 + 0.15 * sin(params.z * 0.7));
    }
    const float3 ink = float3(0.024, 0.024, 0.027);
    float left = 1 - smoothstep(0.0, 0.66, uv.x);
    c = lerp(c, ink, 0.3 + 0.67 * left);
    c = lerp(c, ink, (1 - smoothstep(0.0, 0.3, 1 - uv.y)) * 0.92);
    const float2 v = (uv - 0.5) * float2(params.w / 1.78, 1);
    c *= 1 - 0.35 * smoothstep(0.35, 0.9, length(v));
    return float4(c, 1);
}
)";

struct BackgroundConstants {
    float a_rect[4], b_rect[4], params[4];
};

// --- the launcher ---

// What the launcher fits the settings to: the monitor its window is on and the graphics card the game draws with (the
// high-performance one, as renderer_d3d11.cpp picks it).
struct SystemInfo {
    int width = 0, height = 0, hz = 0;
    std::string gpu;
    uint64_t video_memory = 0;  // the card's own memory; an integrated chip has little or none
    bool dedicated = false;
    uint64_t video_gigabytes() const { return (video_memory + (1ull << 29)) >> 30; }  // rounded: a 4 GB card has a little less
};

// The memory of a card of its own. DXGI's number is a SIZE_T: this 32-bit program reads 3 GB for every larger card. The
// driver's own 64-bit number is in the registry; asking Direct3D for it would wake a sleeping laptop card (runtime.cpp).
uint64_t card_memory(const DXGI_ADAPTER_DESC1& card) {
    for (int i = 0; i < 64; ++i) {  // the display class's keys: 0000, 0001, ..., with gaps
        wchar_t key[112], name[128] = {};
        swprintf_s(key, L"SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}\\%04d", i);
        DWORD size = sizeof(name);
        if (RegGetValueW(HKEY_LOCAL_MACHINE, key, L"DriverDesc", RRF_RT_REG_SZ, nullptr, name, &size) != ERROR_SUCCESS ||
            std::wcscmp(name, card.Description) != 0) {
            continue;
        }
        uint64_t bytes = 0;
        size = sizeof(bytes);
        if (RegGetValueW(HKEY_LOCAL_MACHINE, key, L"HardwareInformation.qwMemorySize", RRF_RT_REG_QWORD | RRF_RT_REG_BINARY,
                         nullptr, &bytes, &size) == ERROR_SUCCESS && bytes > card.DedicatedVideoMemory) {
            return bytes;
        }
    }
    return card.DedicatedVideoMemory;
}

SystemInfo detect_system(HWND window) {
    SystemInfo pc;
    MONITORINFOEXW monitor{};
    monitor.cbSize = sizeof(monitor);
    if (GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTOPRIMARY), &monitor)) {
        DEVMODEW mode{};
        mode.dmSize = sizeof(mode);
        if (EnumDisplaySettingsW(monitor.szDevice, ENUM_CURRENT_SETTINGS, &mode)) {
            pc.width = static_cast<int>(mode.dmPelsWidth);
            pc.height = static_cast<int>(mode.dmPelsHeight);
            pc.hz = static_cast<int>(mode.dmDisplayFrequency);
        }
    }
    ComPtr<IDXGIFactory6> factory;
    ComPtr<IDXGIAdapter1> adapter;
    if (SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))) &&
        SUCCEEDED(factory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter)))) {
        DXGI_ADAPTER_DESC1 desc{};
        adapter->GetDesc1(&desc);
        char name[128] = {};
        WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, name, sizeof(name), nullptr, nullptr);
        pc.gpu = name;
        pc.dedicated = desc.DedicatedVideoMemory >= (1ull << 30);
        pc.video_memory = pc.dedicated ? card_memory(desc) : desc.DedicatedVideoMemory;
    }
    log_line("launcher: %s, %llu MB of its own; screen %dx%d at %d Hz", pc.gpu.c_str(),
             static_cast<unsigned long long>(pc.video_memory >> 20), pc.width, pc.height, pc.hz);
    return pc;
}

// Wider than 16:9 (21:9, 32:9), with room for a few pixels; and that shape's name.
bool wider_than_16_9(const SystemInfo& pc) { return pc.height > 0 && pc.width * 9 > pc.height * 16 + pc.height / 2; }
const char* wide_name(const SystemInfo& pc) { return pc.height > 0 && pc.width >= pc.height * 3 ? "32:9" : "21:9"; }

class Launcher {
public:
    Launcher(HWND window, const std::filesystem::path& exe_directory, bool in_game = false)
        : window_(window), exe_directory_(exe_directory), in_game_(in_game) {}
    std::optional<GameDisc> run(bool questions_only = false);

    // In game: the same pages over the paused game, drawn by the renderer (overlay, on the GPU thread) into its back
    // buffer. Opening pauses the game; closing resumes it once the keys and buttons used are let go.
    void overlay(ID3D11Device* device, ID3D11DeviceContext* context, ID3D11RenderTargetView* target, UINT width,
                 UINT height);
    void request_open() { open_requested_ = true; }
    void request_toggle() { toggle_requested_ = true; }
    bool visible() const { return visible_; }
    void set_disc_path(const std::filesystem::path& path) { disc_path_ = path; }

private:
    // In game, kPlay is the pause page. kQuit is the page that asks before leaving, here and in game.
    enum class Page { kPlay, kSettings, kControls, kAbout, kLauncher, kQuit };

    bool start_graphics();
    void start_imgui();
    void stop_graphics();
    void load_fonts();
    void frame_in_game(float now);
    void header(float since);
    void panel(float now, float since);
    void after_frame(float now, float since);
    void back_to_menu();
    void leave_page_on_left();
    // The page's first widget takes the keyboard and controller focus after Right or Enter in the menu.
    void claim_focus() {
        if (!focus_panel_) return;
        ImGui::SetKeyboardFocusHere();
        ImGui::SetNavCursorVisible(true);  // without it A does nothing until a direction is pressed
        focus_panel_ = false;
    }
    // Keyboard and controller: the menu on the left (handled by side_menu) or the page (ImGui's navigation).
    void configure_navigation() {
        constexpr ImGuiConfigFlags kNavigation = ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
        ImGuiIO& io = ImGui::GetIO();
        if (menu_has_focus_ && !wizard_) {
            io.ConfigFlags &= ~kNavigation;
        } else {
            io.ConfigFlags |= kNavigation;
        }
    }
    void draw_frame_counter(float now);
    void draw_menu_hint(float now);
    void side_menu(float now, float since, const char* const* labels, const Page* targets, int count);
    void bottom_bar(float since);
    void resume();
    void stop_rumble();
    void poll_gamepads(float now);  // every controller slot into ImGui's keys, the left stick as a d-pad
    void focus_ring();              // the launcher's focus look on a standard ImGui widget
    // The selection of keys and controller: one lit row with a leaning mark, drawn under the page's widgets (as in
    // mc3port). A selected button showed nothing more than the value already chosen.
    bool nav_selected() const;
    void focus_frame(ImVec2 a, ImVec2 b);
    bool row_marked_ = false;
    ImVec2 row_a_{}, row_b_{};
    float pad_icon(ImDrawList* list, const char* name, ImVec2 at, float h, bool draw = true);
    void resize_if_needed();
    void upload_art();
    void draw_background(float now);
    void frame(float now, float dt);

    // Layout helpers: design pixels (1600x900) times scale_.
    float px(float value) const { return value * scale_; }
    void text(ImFont* font, float size, ImVec2 at, ImU32 colour, const char* str, float wrap = 0);
    ImVec2 measure(ImFont* font, float size, const char* str, float wrap = 0) const;
    void skewed_rect(ImDrawList* list, ImVec2 a, ImVec2 b, ImU32 left, ImU32 right, float skew_ratio = 0.21f);
    float anim(ImGuiID id, bool on, float speed = 12.0f);

    // Panel content: cursor_ moves down.
    void title(const char* str);
    void page_keyboard_keys(float row_height, float column);
    void page_system_keys(float row_height);
    void page_pad_buttons(float row_height, float column);
    void lead(const char* str);
    // `second_label`: one more button on the row, to the left of the first; `second_pressed` tells when it is pressed.
    bool status(bool good, const char* heading, const char* detail, const char* button_label, const char* id,
                bool pulse = false, const char* second_label = nullptr, const char* second_id = nullptr,
                bool* second_pressed = nullptr);
    bool small_button(const char* label, ImVec2 at, const char* id, ImVec2* size_out = nullptr);
    bool big_button(const char* label, const char* id, bool pulse);
    bool tabs(const char* const* labels, int count, int* current);
    // `restart`: a key the game reads once; in game, the detail says it applies at the next start.
    // `control`: the width (unscaled px) of the control on the row's right, which the detail wraps before.
    void row(const char* heading, const char* detail, bool restart = false, float control = 270);
    // `details`: a second line under each label; `wide`: the control's width (unscaled px), 270 by default.
    bool segmented(const char* id, const char* const* labels, int count, int* current, const char* const* details = nullptr,
                   float wide = 0);
    bool slider(const char* id, float* value, float minimum, float maximum, const char* format);
    // A drop-down list on the row's right (270 px), after row().
    bool combo(const char* id, const char* const* items, int count, int* current);
    bool compact_slider(const char* label, const char* id, float* value, float minimum, float maximum, ImVec2 at,
                        float width);
    // ImGui::SliderFloat with its text hidden and the value drawn beside the grab, on the side with more room, so the
    // grab never covers it.
    bool value_slider(const char* id, float* value, float minimum, float maximum, const char* format, float font_size);
    void steps(int current, int total);

    void page_play();
    bool button_row(const char* heading, const char* detail, const char* label, const char* id);
    std::string apply_auto();
    void aspect_row(bool restart);
    void page_settings();
    void page_controls();
    void page_about();
    void update_row(bool always);
    void page_update();
    bool self_update();
    void start_update_download();
    void install_update();
    bool install_requested_ = false;  // Install pressed: started between frames (install_update)
    bool update_prompt_ = false, update_prompt_shown_ = false;  // the new version's notice, once per start
    Page update_prompt_page_ = Page::kPlay;                      // another page from the menu closes it
    void move_data_row();
    void page_move_data();
    void page_other_saves();
    void other_saves_done(const char* answer);
    void read_saves();
    void saves_rows();
    bool update_available();
    bool installed_copy();
    void page_wizard();
    void page_paused();
    void page_exit();
    void page_launcher();
    // The file dialog makes the game window its owner, which needs the window thread: never while g_ui_mutex is
    // held (that thread waits for it in window_hook). Clicks only ask for it; run() opens it between frames.
    void choose_disc() { choose_disc_requested_ = true; }
    void run_disc_dialog();
    void set_setting(const char* key, float value) { setting_save(key, value); }
    int quality_preset() const;
    void apply_quality(int preset);

    HWND window_;
    std::filesystem::path exe_directory_;
    const bool in_game_;
    std::filesystem::path disc_path_;  // in game: for the logo
    std::atomic<bool> open_requested_{false}, toggle_requested_{false}, visible_{false};
    bool resuming_ = false;
    bool menu_has_focus_ = true, focus_panel_ = false, left_pending_ = false;
    int menu_cursor_ = 0;
    ImGuiID left_from_ = 0;
    float resume_since_ = 0, now_ = 0;
    LARGE_INTEGER clock_start_{};
    uint32_t counted_frames_ = 0;
    float counted_since_ = -1, frames_per_second_ = 0;
    decltype(&XInputSetState) xinput_set_state_ = nullptr;
    ComPtr<ID3D11Device> device_;
    ComPtr<ID3D11DeviceContext> context_;
    ComPtr<IDXGISwapChain1> swap_chain_;
    ComPtr<ID3D11RenderTargetView> target_;
    ComPtr<ID3D11VertexShader> background_vs_;
    ComPtr<ID3D11PixelShader> background_ps_;
    ComPtr<ID3D11Buffer> background_constants_;
    ComPtr<ID3D11SamplerState> sampler_;
    UINT width_ = 0, height_ = 0;
    float scale_ = 1;

    ImFont *body_ = nullptr, *body_bold_ = nullptr, *italic_ = nullptr, *heading_ = nullptr, *black_ = nullptr;
    std::vector<std::pair<int, std::vector<char>>> font_data_;

    std::optional<GameDisc> disc_;
    std::string disc_problem_;
    ComPtr<ID3D11ShaderResourceView> logo_;
    std::vector<ComPtr<ID3D11ShaderResourceView>> artwork_;
    int slide_ = 0;
    float slide_start_ = -100;

    std::unique_ptr<LauncherMusic> music_;
    UpdateCheck updates_;
    std::thread update_thread_, download_thread_;
    std::thread dlss_thread_;  // upscale64 --check: whether DLSS runs here
    std::atomic<int> dlss_ready_{-1};  // -2 no helper beside the game (no rows), -1 still checking, 0 no, 1 yes
    decltype(&XInputGetState) xinput_get_state_ = nullptr;
    bool pad_connected_ = false;
    bool pad_present_[4] = {};
    float pad_rescan_ = -10;
    int stick_x_ = 0, stick_y_ = 0;  // the left stick as a d-pad direction, with hysteresis
    float stick_repeat_at_ = 0;      // when the held stick next counts as a press (kStickDelay, then kStickRate)
    bool opening_buttons_held_ = false;  // Back+Start opened the menu: ignored until let go, or Start would resume it

    Page page_ = Page::kPlay;
    float page_since_ = 0;
    int settings_tab_ = 0;
    float tab_since_ = 0;                 // the settings tab's content fades in from here
    int hover_item_ = -1;                 // side menu: the item the mouse rests on, selected after a short dwell
    float hover_since_ = 0;
    bool hover_armed_ = false;
    int cancel_frame_ = -1;               // the frame a rebinding was cancelled on: B does nothing else then
    bool wizard_ = false;
    SystemInfo system_;
    std::string system_line_, auto_line_;  // what was found; what the Apply button set
    bool move_prompt_ = false;  // the page offering to move an earlier version's files, before all else
    // The page offering to copy the saves found in another folder (other_saves.h), before the game can start.
    std::optional<OtherSaves> other_saves_;
    bool other_saves_failed_ = false;
    // The Game tab's rows on the saves: read at the start and after each copy, not every frame.
    OtherSaves saves_here_;
    std::vector<OtherSaves> saves_backups_;
    std::string saves_line_, restore_line_;  // how the last backup and the last restore went
    bool questions_only_ = false;  // opened for that page alone: the game starts after the answer
    int wizard_step_ = 0;
    int rebinding_ = -1;
    int controls_tab_ = 0;  // the Controls page's tab: 0 the keyboard keys, 1 the mouse, 2 the controller, 3 the PC keys
    int pad_rebinding_ = -1;  // the game button waiting for a button of the controller
    float pad_rebinding_since_ = 0;
    uint32_t pad_buttons_before_ = 0;  // PadButton bits down at the last poll
    int pad_captured_ = -1;            // the button pressed while waiting
    float rebinding_since_ = 0;
    bool done_ = false, play_ = false, choose_disc_requested_ = false;
    float start_time_ = 0;

    ImDrawList* list_ = nullptr;
    ImVec2 origin_;  // panel content top left
    float panel_width_ = 0, cursor_ = 0, row_extra_ = 0;
    float control_drop_ = 0;  // a wide control goes this much lower, on a line of its own under the heading and detail
    // The page's column runs from the top to the bottom bar; a longer page scrolls in it (the wheel, or the selection
    // kept in sight). view_top_/view_bottom_: the part of the screen the page shows.
    float scroll_ = 0, scroll_target_ = 0, view_top_ = 0, view_bottom_ = 0;
    Page scroll_page_ = Page::kPlay;
    int scroll_tab_ = 0;
    ImGuiID scrolled_to_ = 0;  // the selection last brought into sight
    // The page's items come in one after another: each title, row and button counts one (enter_item).
    void enter_item();
    int item_count_ = 0;
    float item_shift_ = 0, page_alpha_ = 1;
    std::unordered_map<ImGuiID, float> anims_;
    WebEffects web_;
    float web_page_since_ = -1;  // page_since_ at the last web burst
    std::vector<ImVec4> drops_;
};

std::vector<char> load_font_resource(int id) {
    HMODULE module = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&load_font_resource), &module);
    HRSRC resource = FindResourceW(module, MAKEINTRESOURCEW(id), RT_RCDATA);
    HGLOBAL handle = resource ? LoadResource(module, resource) : nullptr;
    const char* data = handle ? static_cast<const char*>(LockResource(handle)) : nullptr;
    return data ? std::vector<char>(data, data + SizeofResource(module, resource)) : std::vector<char>();
}

bool Launcher::start_graphics() {
    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0};
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, levels, 2,
                                 D3D11_SDK_VERSION, &device_, nullptr, &context_))) {
        return false;
    }
    ComPtr<IDXGIDevice> dxgi_device;
    ComPtr<IDXGIAdapter> adapter;
    ComPtr<IDXGIFactory2> factory;
    device_.As(&dxgi_device);
    if (!dxgi_device || FAILED(dxgi_device->GetAdapter(&adapter)) || FAILED(adapter->GetParent(IID_PPV_ARGS(&factory)))) {
        return false;
    }
    DXGI_SWAP_CHAIN_DESC1 desc{};
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 2;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    if (FAILED(factory->CreateSwapChainForHwnd(device_.Get(), window_, &desc, nullptr, nullptr, &swap_chain_))) return false;
    factory->MakeWindowAssociation(window_, DXGI_MWA_NO_ALT_ENTER);

    ComPtr<ID3DBlob> vs, ps, errors;
    if (FAILED(D3DCompile(kBackgroundShader, sizeof(kBackgroundShader) - 1, "launcher background", nullptr, nullptr, "vs",
                          "vs_5_0", 0, 0, &vs, &errors)) ||
        FAILED(D3DCompile(kBackgroundShader, sizeof(kBackgroundShader) - 1, "launcher background", nullptr, nullptr, "ps",
                          "ps_5_0", 0, 0, &ps, &errors))) {
        log_line("launcher: background shader: %s", errors ? static_cast<const char*>(errors->GetBufferPointer()) : "?");
        return false;
    }
    device_->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), nullptr, &background_vs_);
    device_->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), nullptr, &background_ps_);
    D3D11_BUFFER_DESC constants{};
    constants.ByteWidth = sizeof(BackgroundConstants);
    constants.Usage = D3D11_USAGE_DEFAULT;
    constants.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    device_->CreateBuffer(&constants, nullptr, &background_constants_);
    D3D11_SAMPLER_DESC sampler{};
    sampler.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler.MaxLOD = D3D11_FLOAT32_MAX;
    device_->CreateSamplerState(&sampler, &sampler_);
    start_imgui();
    return true;
}

// ImGui on device_ and context_, with the launcher's fonts and colours, and SDL for the controller status.
void Launcher::start_imgui() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
    ImGui_ImplWin32_Init(window_);
    ImGui_ImplDX11_Init(device_.Get(), context_.Get());
    load_fonts();

    ImGuiStyle& style = ImGui::GetStyle();
    style.FrameRounding = 0;
    style.FrameBorderSize = 0;
    style.PopupRounding = 0;
    style.GrabMinSize = 14;
    style.GrabRounding = 0;
    ImVec4* colours = style.Colors;
    colours[ImGuiCol_Text] = ImGui::ColorConvertU32ToFloat4(kInk);
    colours[ImGuiCol_FrameBg] = ImVec4(1, 1, 1, 0.07f);
    colours[ImGuiCol_FrameBgHovered] = ImVec4(1, 1, 1, 0.12f);
    colours[ImGuiCol_FrameBgActive] = ImVec4(1, 1, 1, 0.16f);
    colours[ImGuiCol_SliderGrab] = ImGui::ColorConvertU32ToFloat4(kRed);
    colours[ImGuiCol_SliderGrabActive] = ImVec4(1, 0.35f, 0.38f, 1);
    colours[ImGuiCol_PopupBg] = ImVec4(0.07f, 0.07f, 0.08f, 0.97f);
    colours[ImGuiCol_Header] = ImGui::ColorConvertU32ToFloat4(kRed);
    colours[ImGuiCol_HeaderHovered] = ImVec4(0.89f, 0.15f, 0.18f, 0.7f);
    colours[ImGuiCol_HeaderActive] = ImGui::ColorConvertU32ToFloat4(kRedDark);
    colours[ImGuiCol_Button] = ImVec4(1, 1, 1, 0.07f);
    colours[ImGuiCol_ButtonHovered] = ImVec4(0.89f, 0.15f, 0.18f, 0.6f);
    colours[ImGuiCol_NavCursor] = ImVec4(0, 0, 0, 0);  // the widgets draw their own focus (anim, focus_ring)
    colours[ImGuiCol_Border] = ImVec4(1, 1, 1, 0.1f);

    if (gamepad_init()) {
        xinput_get_state_ = gamepad_get_state;
        xinput_set_state_ = gamepad_set_state;
    }
}

void Launcher::load_fonts() {
    ImGuiIO& io = ImGui::GetIO();
    const auto add = [&](int id, bool symbols) -> ImFont* {
        font_data_.emplace_back(id, load_font_resource(id));
        std::vector<char>& data = font_data_.back().second;
        ImFontConfig config;
        config.FontDataOwnedByAtlas = false;
        ImFont* font = data.empty() ? io.Fonts->AddFontDefault()
                                    : io.Fonts->AddFontFromMemoryTTF(data.data(), static_cast<int>(data.size()), 20.0f, &config);
        if (symbols) {  // arrows and other signs Barlow lacks
            ImFontConfig merge;
            merge.MergeMode = true;
            io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\seguisym.ttf", 20.0f, &merge);
        }
        return font;
    };
    body_ = add(IDR_FONT_MEDIUM, true);
    body_bold_ = add(IDR_FONT_SEMIBOLD, true);
    italic_ = add(IDR_FONT_MEDIUM_ITALIC, false);
    heading_ = add(IDR_FONT_EXTRABOLD_ITALIC, false);
    black_ = add(IDR_FONT_BLACK_ITALIC, false);
    io.FontDefault = body_;
}

void Launcher::stop_graphics() {
    music_.reset();  // fades out
    if (update_thread_.joinable()) update_thread_.join();
    updates_.cancel = true;
    if (download_thread_.joinable()) download_thread_.join();
    if (dlss_thread_.joinable()) dlss_thread_.join();
    {
        std::lock_guard<std::recursive_mutex> lock(g_ui_mutex);
        nv2a_set_window_hook(nullptr);
    }
    if (ImGui::GetCurrentContext()) {  // none when Direct3D 11 failed before start_imgui
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
    }
    logo_.Reset();
    artwork_.clear();
    target_.Reset();
    if (context_) {
        context_->ClearState();
        context_->Flush();
    }
    swap_chain_.Reset();
    background_vs_.Reset();
    background_ps_.Reset();
    background_constants_.Reset();
    sampler_.Reset();
    context_.Reset();
    device_.Reset();
}

void Launcher::resize_if_needed() {
    RECT client{};
    GetClientRect(window_, &client);
    const UINT width = std::max<LONG>(1, client.right), height = std::max<LONG>(1, client.bottom);
    if (target_ && width == width_ && height == height_) return;
    target_.Reset();
    swap_chain_->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);
    ComPtr<ID3D11Texture2D> buffer;
    swap_chain_->GetBuffer(0, IID_PPV_ARGS(&buffer));
    device_->CreateRenderTargetView(buffer.Get(), nullptr, &target_);
    width_ = width;
    height_ = height;
    scale_ = launcher_scale(static_cast<float>(width), static_cast<float>(height));
}

}  // namespace

std::vector<uint8_t> resource_picture(int id, const GUID& format, uint32_t& picture_width, uint32_t& picture_height) {
    const std::vector<char> file = load_font_resource(id);
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICFormatConverter> converter;
    UINT width = 0, height = 0;
    if (file.empty() || FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) ||
        FAILED(factory->CreateStream(&stream)) ||
        FAILED(stream->InitializeFromMemory(reinterpret_cast<BYTE*>(const_cast<char*>(file.data())), static_cast<DWORD>(file.size()))) ||
        FAILED(factory->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &decoder)) ||
        FAILED(decoder->GetFrame(0, &frame)) || FAILED(factory->CreateFormatConverter(&converter)) ||
        FAILED(converter->Initialize(frame.Get(), format, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) ||
        FAILED(converter->GetSize(&width, &height)) || !width || !height) {
        return {};
    }
    std::vector<uint8_t> pixels(static_cast<size_t>(width) * height * 4);
    if (FAILED(converter->CopyPixels(nullptr, width * 4, static_cast<UINT>(pixels.size()), pixels.data()))) return {};
    picture_width = width, picture_height = height;
    return pixels;
}

namespace {

// A picture in the DLL's resources (a background, the logo) as a texture.
ComPtr<ID3D11ShaderResourceView> picture_texture(ID3D11Device* device, int id) {
    uint32_t width = 0, height = 0;
    const std::vector<uint8_t> pixels = resource_picture(id, GUID_WICPixelFormat32bppRGBA, width, height);
    if (pixels.empty()) return nullptr;
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    const D3D11_SUBRESOURCE_DATA data{pixels.data(), width * 4, 0};
    ComPtr<ID3D11Texture2D> texture;
    ComPtr<ID3D11ShaderResourceView> view;
    if (SUCCEEDED(device->CreateTexture2D(&desc, &data, &texture))) device->CreateShaderResourceView(texture.Get(), nullptr, &view);
    return view;
}

// The logo at the first frame; outside the game (inside it the game is the background) the pictures too, in random order.
void Launcher::upload_art() {
    if (!logo_) logo_ = picture_texture(device_.Get(), IDR_LOGO);
    if (!artwork_.empty() || in_game_) return;
    for (int id = IDR_LAUNCHER_BG_FIRST; id < IDR_LAUNCHER_BG_FIRST + IDR_LAUNCHER_BG_COUNT; ++id) {
        if (ComPtr<ID3D11ShaderResourceView> view = picture_texture(device_.Get(), id)) artwork_.push_back(view);
    }
    std::shuffle(artwork_.begin(), artwork_.end(), std::mt19937(std::random_device{}()));
    slide_ = 0;
    slide_start_ = -100;
}

// The part of a 1376x768 picture covering the screen, zoomed by `zoom`, panned by `pan`.
void cover_rect(float screen_aspect, float zoom, float pan, float* rect) {
    constexpr float kWidth = 1376.0f / 768.0f, kHeight = 1;
    float w, h;
    if (screen_aspect < kWidth / kHeight) {
        h = kHeight / zoom;
        w = h * screen_aspect;
    } else {
        w = kWidth / zoom;
        h = w / screen_aspect;
    }
    const float cx = std::clamp(kWidth * (0.5f - pan), w / 2, kWidth - w / 2);
    const float cy = kHeight * 0.5f;
    rect[0] = (cx - w / 2) / kWidth;
    rect[1] = (cy - h / 2) / kHeight;
    rect[2] = w / kWidth;
    rect[3] = h / kHeight;
}

void Launcher::draw_background(float now) {
    constexpr float kSlide = 7.0f, kFade = 1.6f, kZoomTime = 9.0f;
    if (!artwork_.empty() && now - slide_start_ >= kSlide) {
        slide_ = slide_start_ < 0 ? 0 : (slide_ + 1) % static_cast<int>(artwork_.size());
        slide_start_ = now;
    }
    BackgroundConstants constants{};
    const float aspect = static_cast<float>(width_) / static_cast<float>(height_);
    ID3D11ShaderResourceView* views[2] = {};
    if (!artwork_.empty()) {
        const int previous = (slide_ + static_cast<int>(artwork_.size()) - 1) % static_cast<int>(artwork_.size());
        const float age = now - slide_start_;
        const float previous_age = age + kSlide;
        const float fade_in = artwork_.size() > 1 ? std::clamp(age / kFade, 0.0f, 1.0f) : 1.0f;
        cover_rect(aspect, 1.08f + 0.10f * std::min(previous_age / kZoomTime, 1.0f),
                   0.02f * std::min(previous_age / kZoomTime, 1.0f), constants.a_rect);
        cover_rect(aspect, 1.08f + 0.10f * std::min(age / kZoomTime, 1.0f), 0.02f * std::min(age / kZoomTime, 1.0f),
                   constants.b_rect);
        constants.params[0] = fade_in;
        constants.params[1] = 1;
        views[0] = artwork_[previous].Get();
        views[1] = artwork_[slide_].Get();
    }
    constants.params[2] = now;
    constants.params[3] = aspect;
    context_->UpdateSubresource(background_constants_.Get(), 0, nullptr, &constants, 0, 0);
    ID3D11RenderTargetView* target = target_.Get();
    context_->OMSetRenderTargets(1, &target, nullptr);
    const D3D11_VIEWPORT viewport{0, 0, static_cast<float>(width_), static_cast<float>(height_), 0, 1};
    context_->RSSetViewports(1, &viewport);
    context_->IASetInputLayout(nullptr);
    context_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context_->VSSetShader(background_vs_.Get(), nullptr, 0);
    context_->PSSetShader(background_ps_.Get(), nullptr, 0);
    ID3D11Buffer* buffer = background_constants_.Get();
    context_->PSSetConstantBuffers(0, 1, &buffer);
    context_->PSSetShaderResources(0, 2, views);
    ID3D11SamplerState* sampler = sampler_.Get();
    context_->PSSetSamplers(0, 1, &sampler);
    context_->Draw(3, 0);
}

// --- drawing helpers ---

void Launcher::text(ImFont* font, float size, ImVec2 at, ImU32 colour, const char* str, float wrap) {
    list_->AddText(font, size, at, fade(colour), str, nullptr, wrap);
}

ImVec2 Launcher::measure(ImFont* font, float size, const char* str, float wrap) const {
    return font->CalcTextSizeA(size, FLT_MAX, wrap, str);
}

// A parallelogram leaning right like the game's italic menus, coloured left to right.
void Launcher::skewed_rect(ImDrawList* list, ImVec2 a, ImVec2 b, ImU32 left, ImU32 right, float skew_ratio) {
    const float skew = (b.y - a.y) * skew_ratio;
    const ImVec2 uv = ImGui::GetDrawListSharedData()->TexUvWhitePixel;
    list->PrimReserve(6, 4);
    const ImDrawIdx index = static_cast<ImDrawIdx>(list->_VtxCurrentIdx);
    list->PrimWriteIdx(index);
    list->PrimWriteIdx(static_cast<ImDrawIdx>(index + 1));
    list->PrimWriteIdx(static_cast<ImDrawIdx>(index + 2));
    list->PrimWriteIdx(index);
    list->PrimWriteIdx(static_cast<ImDrawIdx>(index + 2));
    list->PrimWriteIdx(static_cast<ImDrawIdx>(index + 3));
    list->PrimWriteVtx(ImVec2(a.x + skew, a.y), uv, fade(left));
    list->PrimWriteVtx(ImVec2(b.x + skew, a.y), uv, fade(right));
    list->PrimWriteVtx(ImVec2(b.x, b.y), uv, fade(right));
    list->PrimWriteVtx(ImVec2(a.x, b.y), uv, fade(left));
}

float Launcher::anim(ImGuiID id, bool on, float speed) {
    float& value = anims_[id];
    value += ((on ? 1.0f : 0.0f) - value) * std::min(1.0f, ImGui::GetIO().DeltaTime * speed);
    return value;
}

void Launcher::title(const char* str) {
    enter_item();
    text(black_, px(48), ImVec2(origin_.x, origin_.y + cursor_), kInk, str);
    cursor_ += px(56);
}

void Launcher::lead(const char* str) {
    enter_item();
    const ImVec2 size = measure(body_, px(21), str, panel_width_);
    text(body_, px(21), ImVec2(origin_.x, origin_.y + cursor_), kDim, str, panel_width_);
    cursor_ += size.y + px(20);
}

bool Launcher::small_button(const char* label, ImVec2 at, const char* id, ImVec2* size_out) {
    const ImVec2 size = measure(body_bold_, px(18), label);
    const ImVec2 box(size.x + px(28), size.y + px(12));
    ImGui::SetCursorScreenPos(at);
    claim_focus();
    const bool pressed = ImGui::InvisibleButton(id, box, kNavigable);
    const float hot = anim(ImGui::GetItemID(), ImGui::IsItemHovered() || ImGui::IsItemFocused());
    if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    focus_frame(ImVec2(origin_.x - px(24), at.y - px(7)), ImVec2(origin_.x + panel_width_ + px(14), at.y + box.y + px(7)));
    list_->AddRectFilled(at, ImVec2(at.x + box.x, at.y + box.y), fade(kRed, hot * 0.25f));
    list_->AddRect(at, ImVec2(at.x + box.x, at.y + box.y), fade(mix(IM_COL32(255, 255, 255, 60), kRed, hot)), 0, 0, px(1.5f));
    text(body_bold_, px(18), ImVec2(at.x + px(14), at.y + px(6)), mix(kInk, IM_COL32(255, 120, 125, 255), hot), label);
    if (size_out) *size_out = box;
    return pressed;
}

bool Launcher::status(bool good, const char* heading, const char* detail, const char* button_label, const char* id,
                      bool pulse, const char* second_label, const char* second_id, bool* second_pressed) {
    enter_item();
    const float height = px(64);
    const ImVec2 a(origin_.x, origin_.y + cursor_), b(origin_.x + panel_width_, a.y + height);
    const ImU32 accent = good ? kGreen : kAmber;
    list_->AddRectFilled(a, b, fade(pulse ? IM_COL32(255, 178, 30, 22) : IM_COL32(255, 255, 255, 10)));
    list_->AddRectFilled(a, ImVec2(a.x + px(4), b.y), fade(accent));
    const ImVec2 dot(a.x + px(26), a.y + height / 2);
    list_->AddCircleFilled(dot, px(6), fade(accent));
    list_->AddCircleFilled(dot, px(12), fade(accent, 0.18f));
    if (pulse) {
        const float p = std::fmod(static_cast<float>(ImGui::GetTime()), 1.8f) / 1.8f;
        list_->AddCircle(dot, px(12) + px(14) * p, fade(accent, 0.6f * (1 - p)), 0, px(2));
    }
    const float button_x = button_label ? b.x - measure(body_bold_, px(18), button_label).x - px(28) - px(14) : b.x;
    const float second_x = second_label ? button_x - measure(body_bold_, px(18), second_label).x - px(28) - px(10) : button_x;
    list_->PushClipRect(a, ImVec2(second_x - px(12), b.y), true);  // texts stop before the buttons
    text(body_bold_, px(21), ImVec2(a.x + px(46), a.y + px(9)), kInk, heading);
    text(body_, px(17), ImVec2(a.x + px(46), a.y + px(35)), kDim, detail);
    list_->PopClipRect();
    if (second_label && small_button(second_label, ImVec2(second_x, a.y + px(14)), second_id) && second_pressed) {
        *second_pressed = true;
    }
    const bool pressed = button_label && small_button(button_label, ImVec2(button_x, a.y + px(14)), id);
    if (button_label) focus_frame(ImVec2(a.x - px(24), a.y), ImVec2(b.x + px(14), b.y));
    cursor_ += height + px(10);
    return pressed;
}

bool Launcher::big_button(const char* label, const char* id, bool pulse) {
    enter_item();
    const ImVec2 size = measure(black_, px(40), label);
    const ImVec2 a(origin_.x, origin_.y + cursor_ + px(10)), b(a.x + size.x + px(110), a.y + px(64));
    ImGui::SetCursorScreenPos(a);
    claim_focus();
    const bool pressed = ImGui::InvisibleButton(id, ImVec2(b.x - a.x + px(14), b.y - a.y), kNavigable);
    const float hot = anim(ImGui::GetItemID(), ImGui::IsItemHovered() || ImGui::IsItemFocused());
    if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    focus_frame(ImVec2(origin_.x - px(24), a.y - px(8)), ImVec2(origin_.x + panel_width_ + px(14), b.y + px(8)));
    if (pulse) {
        const float p = std::fmod(static_cast<float>(ImGui::GetTime()), 2.2f) / 2.2f / 0.7f;
        if (p < 1) {
            const float grow = px(18) * p;
            skewed_rect(list_, ImVec2(a.x - grow, a.y - grow), ImVec2(b.x + grow, b.y + grow), fade(kRed, 0.45f * (1 - p)),
                        fade(kRed, 0.45f * (1 - p)));
        }
    }
    skewed_rect(list_, a, b, mix(kRed, IM_COL32(255, 80, 88, 255), hot * 0.6f), mix(kRedDark, kRed, hot * 0.5f));
    if (pulse) {  // ready: a light runs round the button's edge, a lap every 2.4 s
        const float skew = (b.y - a.y) * 0.21f;
        const ImVec2 corners[] = {ImVec2(a.x + skew, a.y), ImVec2(b.x + skew, a.y), b, ImVec2(a.x, b.y)};  // skewed_rect's
        float lengths[4], perimeter = 0;
        for (int i = 0; i < 4; ++i) {
            const float dx = corners[(i + 1) % 4].x - corners[i].x, dy = corners[(i + 1) % 4].y - corners[i].y;
            perimeter += lengths[i] = std::sqrt(dx * dx + dy * dy);
        }
        const float head = std::fmod(static_cast<float>(ImGui::GetTime()) / 2.4f, 1.0f) * perimeter, tail = px(160);
        constexpr int kSteps = 24;
        for (int s = 0; s < kSteps; ++s) {  // the tail fades out behind the head
            const float d0 = head - tail * static_cast<float>(s) / kSteps, d1 = head - tail * static_cast<float>(s + 1) / kSteps;
            const auto point = [&](float d) {
                d = std::fmod(d + perimeter, perimeter);
                int i = 0;
                while (i < 3 && d > lengths[i]) d -= lengths[i++];
                return ImLerp(corners[i], corners[(i + 1) % 4], d / lengths[i]);
            };
            const float light = 1 - static_cast<float>(s) / kSteps;
            list_->AddLine(point(d0), point(d1), fade(mix(IM_COL32(255, 178, 30, 255), IM_COL32_WHITE, light), light), px(3));
        }
    }
    text(black_, px(40), ImVec2(a.x + px(55) + px(7), a.y + px(10)), IM_COL32(255, 255, 255, 255), label);
    cursor_ += px(90);
    return pressed;
}

bool Launcher::tabs(const char* const* labels, int count, int* current) {
    enter_item();
    float x = origin_.x;
    bool changed = false;
    for (int i = 0; i < count; ++i) {
        const ImVec2 size = measure(heading_, px(22), labels[i]);
        ImGui::SetCursorScreenPos(ImVec2(x, origin_.y + cursor_));
        ImGui::PushID(i);
        if (i == 0) claim_focus();
        if (ImGui::InvisibleButton("##tab", ImVec2(size.x, size.y + px(10)), kNavigable)) {
            *current = i;
            changed = true;
        }
        const float hot = anim(ImGui::GetItemID(), ImGui::IsItemHovered() || ImGui::IsItemFocused());
        if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        focus_frame(ImVec2(ImGui::GetItemRectMin().x - px(16), ImGui::GetItemRectMin().y - px(4)), ImGui::GetItemRectMax());
        ImGui::PopID();
        const bool on = *current == i;
        text(heading_, px(22), ImVec2(x, origin_.y + cursor_), on ? kInk : mix(kDim, kInk, hot), labels[i]);
        if (on) list_->AddRectFilled(ImVec2(x, origin_.y + cursor_ + size.y + px(4)), ImVec2(x + size.x, origin_.y + cursor_ + size.y + px(8)), fade(kRed));
        x += size.x + px(28);
    }
    cursor_ += px(48);
    return changed;
}

void Launcher::row(const char* heading, const char* detail, bool restart, float control) {
    enter_item();
    text(body_bold_, px(20), ImVec2(origin_.x, origin_.y + cursor_ + px(4)), kInk, heading);
    const bool next_start = restart && in_game_;
    if (next_start) detail = T().next_start;
    if (!detail) return;
    // Under the heading, left of the control (`control` wide); a wide one (squeezed beside it, the detail took four
    // lines, and beside the heading it ran into it) goes on a line of its own under both. A longer detail wraps, and
    // the row grows by the extra lines.
    const bool wide = control >= 330;
    const float wrap = wide ? panel_width_ : panel_width_ - px(control + 20);
    text(body_, px(16), ImVec2(origin_.x, origin_.y + cursor_ + px(29)), next_start ? kAmber : kDim, detail, wrap);
    const float lines = measure(body_, px(16), detail, wrap).y;
    if (wide) control_drop_ = px(29) + lines + px(8) - px(6);
    row_extra_ = wide ? control_drop_ : std::max(0.0f, lines - px(20));
}

bool Launcher::segmented(const char* id, const char* const* labels, int count, int* current, const char* const* details,
                         float wide) {
    const float width = px(wide > 0 ? wide : 270), height = px(details ? 50 : 36);
    const ImVec2 a(origin_.x + panel_width_ - width, origin_.y + cursor_ + px(6) + control_drop_);
    skewed_rect(list_, a, ImVec2(a.x + width, a.y + height), IM_COL32(255, 255, 255, 18), IM_COL32(255, 255, 255, 18));
    const float cell = width / static_cast<float>(count);
    bool changed = false;
    ImGui::PushID(id);
    for (int i = 0; i < count; ++i) {
        const ImVec2 c(a.x + cell * static_cast<float>(i), a.y);
        ImGui::SetCursorScreenPos(c);
        ImGui::PushID(i);
        if (i == *current) claim_focus();
        if (ImGui::InvisibleButton("##segment", ImVec2(cell, height), kNavigable) && *current != i) {
            *current = i;
            changed = true;
        }
        focus_frame(ImVec2(origin_.x - px(24), origin_.y + cursor_),
                    ImVec2(origin_.x + panel_width_ + px(14), origin_.y + cursor_ + px(details ? 66 : 52) + row_extra_));
        const float hot = anim(ImGui::GetItemID(), ImGui::IsItemHovered() || ImGui::IsItemFocused());
        if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        const float on = anim(ImGui::GetItemID() + 1, *current == i, 16);
        ImGui::PopID();
        if (on > 0.01f || hot > 0.01f) {
            skewed_rect(list_, c, ImVec2(c.x + cell, c.y + height), fade(mix(IM_COL32(255, 255, 255, 30), kRed, on), std::max(on, hot)),
                        fade(mix(IM_COL32(255, 255, 255, 30), kRedDark, on), std::max(on, hot)));
        }
        const ImVec2 size = measure(body_bold_, px(18), labels[i]);
        const ImU32 ink = mix(kDim, IM_COL32(255, 255, 255, 255), std::max(on, hot));
        if (details && details[i]) {  // a second, smaller line under the label (the lines of a resolution)
            const ImVec2 detail = measure(body_, px(14), details[i]);
            const float top = c.y + (height - size.y - detail.y) / 2;
            text(body_bold_, px(18), ImVec2(c.x + (cell - size.x) / 2 + px(3), top), ink, labels[i]);
            text(body_, px(14), ImVec2(c.x + (cell - detail.x) / 2 + px(2), top + size.y), fade(ink, 0.75f), details[i]);
        } else {
            text(body_bold_, px(18), ImVec2(c.x + (cell - size.x) / 2 + px(3), c.y + (height - size.y) / 2), ink, labels[i]);
        }
    }
    ImGui::PopID();
    cursor_ += px(details ? 72 : 58) + row_extra_;
    row_extra_ = 0, control_drop_ = 0;
    list_->AddLine(ImVec2(origin_.x, origin_.y + cursor_ - px(6)), ImVec2(origin_.x + panel_width_, origin_.y + cursor_ - px(6)), fade(IM_COL32(255, 255, 255, 16)));
    return changed;
}

// A slider with its label above it, at `at` and `width` wide, for two columns of values: half the rows of slider().
// It leaves cursor_ alone; the caller lays the columns out.
bool Launcher::value_slider(const char* id, float* value, float minimum, float maximum, const char* format,
                            float font_size) {
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(0, 0, 0, 0));
    const bool changed = ImGui::SliderFloat(id, value, minimum, maximum, format);
    ImGui::PopStyleColor();
    char label[32];
    std::snprintf(label, sizeof(label), format, *value);
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax(), size = measure(body_bold_, font_size, label);
    const float grab = ImGui::GetStyle().GrabMinSize, t = std::clamp((*value - minimum) / (maximum - minimum), 0.0f, 1.0f);
    const float centre = a.x + 2 + grab / 2 + t * (b.x - a.x - 4 - grab);  // ImGui's grab, 2 px in from the frame
    list_->AddRectFilled(ImVec2(a.x + 2, a.y + 2), ImVec2(centre, b.y - 2), fade(kRed, 0.22f));
    const float x = t < 0.5f ? centre + grab / 2 + px(8) : centre - grab / 2 - px(8) - size.x;
    text(body_bold_, font_size, ImVec2(x, a.y + (b.y - a.y - size.y) / 2), kInk, label);
    return changed;
}

bool Launcher::compact_slider(const char* label, const char* id, float* value, float minimum, float maximum, ImVec2 at,
                              float width) {
    text(body_, px(15), at, fade(kDim), label);
    ImGui::SetCursorScreenPos(ImVec2(at.x, at.y + px(20)));
    ImGui::PushItemWidth(width);
    ImGui::PushFont(body_bold_, px(16));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(px(8), px(3)));
    claim_focus();
    const bool changed = value_slider(id, value, minimum, maximum, "%.2f", px(16));
    focus_ring();
    focus_frame(ImVec2(at.x - px(14), at.y - px(3)), ImVec2(at.x + width + px(8), at.y + px(46)));
    ImGui::PopStyleVar();
    ImGui::PopFont();
    ImGui::PopItemWidth();
    return changed;
}

bool Launcher::combo(const char* id, const char* const* items, int count, int* current) {
    ImGui::SetCursorScreenPos(ImVec2(origin_.x + panel_width_ - px(270), origin_.y + cursor_ + px(8)));
    ImGui::PushItemWidth(px(270));
    ImGui::PushFont(body_bold_, px(18));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(px(8), px(5)));
    claim_focus();
    const bool changed = ImGui::Combo(id, current, items, count);
    focus_ring();
    focus_frame(ImVec2(origin_.x - px(24), origin_.y + cursor_), ImVec2(origin_.x + panel_width_ + px(14), origin_.y + cursor_ + px(52) + row_extra_));
    ImGui::PopStyleVar();
    ImGui::PopFont();
    ImGui::PopItemWidth();
    cursor_ += px(58) + row_extra_;
    row_extra_ = 0;
    list_->AddLine(ImVec2(origin_.x, origin_.y + cursor_ - px(6)), ImVec2(origin_.x + panel_width_, origin_.y + cursor_ - px(6)), fade(IM_COL32(255, 255, 255, 16)));
    return changed;
}

bool Launcher::slider(const char* id, float* value, float minimum, float maximum, const char* format) {
    const float width = px(270);
    ImGui::SetCursorScreenPos(ImVec2(origin_.x + panel_width_ - width, origin_.y + cursor_ + px(8)));
    ImGui::PushItemWidth(width);
    ImGui::PushFont(body_bold_, px(18));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(px(8), px(5)));
    claim_focus();
    const bool changed = value_slider(id, value, minimum, maximum, format, px(18));
    focus_ring();
    focus_frame(ImVec2(origin_.x - px(24), origin_.y + cursor_), ImVec2(origin_.x + panel_width_ + px(14), origin_.y + cursor_ + px(46) + row_extra_));
    ImGui::PopStyleVar();
    ImGui::PopFont();
    ImGui::PopItemWidth();
    cursor_ += px(52) + row_extra_;
    row_extra_ = 0;
    list_->AddLine(ImVec2(origin_.x, origin_.y + cursor_ - px(6)), ImVec2(origin_.x + panel_width_, origin_.y + cursor_ - px(6)), fade(IM_COL32(255, 255, 255, 16)));
    return changed;
}

void Launcher::steps(int current, int total) {
    const float gap = px(10), width = (panel_width_ - gap * static_cast<float>(total - 1)) / static_cast<float>(total);
    for (int i = 0; i < total; ++i) {
        const ImVec2 a(origin_.x + (width + gap) * static_cast<float>(i), origin_.y + cursor_);
        const ImU32 colour = i <= current ? kRed : IM_COL32(255, 255, 255, 26);
        skewed_rect(list_, a, ImVec2(a.x + width, a.y + px(5)), colour, colour, 1.0f);
    }
    cursor_ += px(26);
}

// Whether NVIDIA DLSS runs on this PC: the helper beside the exe (upscale64.exe, with NVIDIA's DLL) answers
// --check with 0 (about 2 s: NGX starts). Its line goes to the log.
bool dlss_available() {
    const std::filesystem::path helper = program_directory() / L"upscale64.exe";
    std::error_code ignored;
    if (!std::filesystem::exists(helper, ignored)) {
        log_line("launcher: DLSS: no upscale64.exe beside the game");
        return false;
    }
    SECURITY_ATTRIBUTES inherit{sizeof(inherit), nullptr, TRUE};
    HANDLE read = nullptr, write = nullptr;
    if (!CreatePipe(&read, &write, &inherit, 0)) return false;
    SetHandleInformation(read, HANDLE_FLAG_INHERIT, 0);
    STARTUPINFOW startup{sizeof(startup)};
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdOutput = startup.hStdError = write;
    std::wstring command = L"\"" + helper.wstring() + L"\" --check";
    PROCESS_INFORMATION process{};
    const bool started = CreateProcessW(helper.c_str(), command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr,
                                        nullptr, &startup, &process);
    CloseHandle(write);
    DWORD code = 1;
    if (started) {
        char line[256] = {};
        DWORD got = 0;
        ReadFile(read, line, sizeof(line) - 1, &got, nullptr);
        line[got] = 0;
        line[std::strcspn(line, "\r\n")] = 0;
        if (WaitForSingleObject(process.hProcess, 15000) != WAIT_OBJECT_0) TerminateProcess(process.hProcess, 1);
        GetExitCodeProcess(process.hProcess, &code);
        CloseHandle(process.hProcess);
        CloseHandle(process.hThread);
        log_line("launcher: %s", line[0] ? line : "DLSS: the helper said nothing");
    }
    CloseHandle(read);
    return started && code == 0;
}

// The profiles' scale, the screen's lines over the drawn ones (as DLSS's own: Quality 1.5, Balanced 1.72, Performance 2).
constexpr float kProfileRatio[] = {1.0f, 1.5f, 1.72f, 2.0f};

// --- settings ---

// Internal resolution (render_scale): the picture's height, the game drawing 480 lines. 0, Automatic: as many lines
// as the screen has.
struct Resolution {
    float scale;
    const char *name, *lines;
};
constexpr Resolution kResolutions[] = {{0, "Auto", nullptr},        {1, "SD", "480p"},  {1.5f, "HD", "720p"},
                                       {2.25f, "Full HD", "1080p"}, {3, "2K", "1440p"}, {4.5f, "4K", "2160p"}};
constexpr int kResolutionCount = static_cast<int>(std::size(kResolutions));

// The choice for a render_scale; an earlier version's 2 or 4 shows as the nearest one.
int resolution_index(float scale) {
    if (scale <= 0) return 0;
    int best = 1;
    for (int i = 1; i < kResolutionCount; ++i) {
        if (std::fabs(kResolutions[i].scale - scale) < std::fabs(kResolutions[best].scale - scale)) best = i;
    }
    return best;
}

// The quality presets leave the resolution alone (its own row): choosing one never undoes the other.
struct Quality {
    float anisotropy, effects, ambient_occlusion;
};
constexpr Quality kQualities[3] = {{1, 0, 0}, {8, 1, 0}, {16, 1, 0.6f}};  // High: the defaults

int Launcher::quality_preset() const {
    for (int i = 0; i < 3; ++i) {
        const Quality& q = kQualities[i];
        if (setting("anisotropy") == q.anisotropy && (setting("effects") != 0) == (q.effects != 0) &&
            setting("ambient_occlusion") == q.ambient_occlusion) {
            return i;
        }
    }
    return -1;
}

void Launcher::apply_quality(int preset) {
    const Quality& q = kQualities[preset];
    set_setting("anisotropy", q.anisotropy);
    set_setting("effects", q.effects);
    set_setting("ambient_occlusion", q.ambient_occlusion);
}

// The controller's own symbols in the launcher and the menu: PlayStation's for a DualSense, DualShock 4 or 3 (SDL's
// type of the first pad), or RecompLauncher's {pad} (RECOMPLAUNCHER_PAD) while none is connected. Looked up at most
// once a second.
SDL_GamepadType pad_type() {
    static ULONGLONG next = 0;
    static SDL_GamepadType type = SDL_GAMEPAD_TYPE_UNKNOWN;
    const ULONGLONG now = GetTickCount64();
    if (now < next) return type;
    next = now + 1000;
    type = SDL_GAMEPAD_TYPE_UNKNOWN;
    int count = 0;
    if (SDL_JoystickID* ids = SDL_GetGamepads(&count)) {
        if (count > 0) type = SDL_GetGamepadTypeForID(ids[0]);
        SDL_free(ids);
    }
    wchar_t pad[16] = {};
    if (type == SDL_GAMEPAD_TYPE_UNKNOWN && GetEnvironmentVariableW(L"RECOMPLAUNCHER_PAD", pad, 16) &&
        std::wcscmp(pad, L"playstation") == 0) {
        type = SDL_GAMEPAD_TYPE_PS5;
    }
    return type;
}

bool playstation_pad() {
    const SDL_GamepadType type = pad_type();
    return type == SDL_GAMEPAD_TYPE_PS3 || type == SDL_GAMEPAD_TYPE_PS4 || type == SDL_GAMEPAD_TYPE_PS5;
}

// An Xbox button's name as PlayStation calls the same button ("A" is the cross, "LB" is L1); nullptr for the others.
const char* playstation_name(const std::string& xbox) {
    static const char* const names[][2] = {
        {"A", "\xE2\x9C\x95"}, {"B", "\xE2\x97\x8B"}, {"X", "\xE2\x96\xA1"}, {"Y", "\xE2\x96\xB3"},
        {"LB", "L1"},          {"RB", "R1"},          {"White", "L1"},       {"Black", "R1"},
        {"LT", "L2"},          {"RT", "R2"},          {"Start", "Options"}};
    for (const auto& name : names) {
        if (xbox == name[0]) return name[1];
    }
    if (xbox == "Back") return pad_type() == SDL_GAMEPAD_TYPE_PS5 ? "Create" : pad_type() == SDL_GAMEPAD_TYPE_PS4 ? "Share" : "Select";
    return nullptr;
}

// A line of button names ("D-pad · A · B · LB RB · Start", "F1 · Back+Start") with the pad's own names.
std::string pad_text(const char* text) {
    if (!playstation_pad()) return text;
    std::string out, word;
    for (const char* c = text;; ++c) {
        if (*c && *c != ' ' && *c != '+') {
            word += *c;
            continue;
        }
        const char* name = playstation_name(word);
        out += name ? name : word;
        word.clear();
        if (!*c) return out;
        out += *c;
    }
}

// A Controls row named only after its Xbox button ("Y button", "Black button", "LB (White)"), named after PlayStation's
// button instead with a PlayStation pad ("triangle button", "R1 button"); other rows as they are.
std::string row_label(const char* button, const char* label) {
    const std::string b = button;
    const bool named_after_button = b == "Y" || b == "Black" || b == "White" || b == "LB" || b == "RB";
    if (!named_after_button || !playstation_pad()) return label;
    char named[64];
    std::snprintf(named, sizeof(named), in_language("%s button", "Pulsante %s", "Bot\xC3\xA3o %s", "Bot\xC3\xB3n %s"),
                  playstation_name(b));
    return named;
}

// In the game: a setting the game or the renderer reads only at start (the rows marked "next start") has changed.
bool restart_pending() {
    for (const char* key :
         {"game_language", "frame_rate", "vsync", "widescreen", "render_scale", "upscaler", "upscaler_quality", "sharp_2d", "sharp_textures", "draw_distance"}) {
        if (setting(key) != setting_at_start(key)) return true;
    }
    return false;
}

// Started by RecompLauncher, sm2.exe starts the next process itself (restart_codes.h), so the one it watches lasts.
static bool supervised() {
    if (!GetEnvironmentVariableW(L"SM2_SUPERVISED", nullptr, 0)) return false;
    AllowSetForegroundWindow(ASFW_ANY);  // this window is in front: the next process's may come in front too
    return true;
}

// The game closes and the launcher opens again, as at the first start: settings that need a restart and the disc can
// be changed there. The command line stays (a frontend's disc is still the one shown).
void back_to_launcher() {
    if (supervised()) {
        log_line("game menu: back to the launcher");
        end_process(SM2_EXIT_BACK_TO_LAUNCHER);
    }
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring command = GetCommandLineW();
    SetEnvironmentVariableW(L"SM2_SKIP_LAUNCHER", nullptr);
    SetEnvironmentVariableW(L"SM2_SHOW_LAUNCHER", L"1");
    SetEnvironmentVariableW(L"SM2_RESTART_FROM", std::to_wstring(GetCurrentProcessId()).c_str());
    STARTUPINFOW startup{sizeof(startup)};
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(exe, command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process)) {
        log_line("game menu: back to the launcher failed (error %lu)", GetLastError());
        return;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    log_line("game menu: back to the launcher");
    end_process(0);
}

// A new sm2.exe, with the same command line, straight into the game (SM2_SKIP_LAUNCHER); it waits for this one to
// end (SM2_RESTART_FROM, runtime.cpp) before it opens the log, the settings and the saves.
void restart_game() {
    if (supervised()) {
        log_line("game menu: restart");
        end_process(SM2_EXIT_RESTART_GAME);
    }
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring command = GetCommandLineW();
    SetEnvironmentVariableW(L"SM2_SHOW_LAUNCHER", nullptr);  // after "Back to the launcher": a restart goes straight on
    SetEnvironmentVariableW(L"SM2_SKIP_LAUNCHER", L"1");
    SetEnvironmentVariableW(L"SM2_RESTART_FROM", std::to_wstring(GetCurrentProcessId()).c_str());
    STARTUPINFOW startup{sizeof(startup)};
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(exe, command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process)) {
        log_line("game menu: restart failed (error %lu)", GetLastError());
        return;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    log_line("game menu: restart");
    end_process(0);
}

// A new sm2.exe that moves the old data folder before it opens anything there, back in the launcher.
void restart_to_move_old_data() {
    if (supervised()) {
        log_line("launcher: restart to move the old data");
        end_process(SM2_EXIT_MOVE_OLD_DATA);
    }
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring command = GetCommandLineW();
    SetEnvironmentVariableW(L"SM2_MOVE_OLD_DATA", L"1");
    SetEnvironmentVariableW(L"SM2_RESTART_FROM", std::to_wstring(GetCurrentProcessId()).c_str());
    STARTUPINFOW startup{sizeof(startup)};
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(exe, command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process)) {
        log_line("launcher: restart to move the old data failed (error %lu)", GetLastError());
        return;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    log_line("launcher: restart to move the old data");
    end_process(0);
}

void Launcher::run_disc_dialog() {
    log_line("launcher: opening the file dialog");
    std::filesystem::path chosen;
    try {
        chosen = ask_for_disc_image(window_);
    } catch (const std::exception& e) {
        log_line("launcher: file dialog failed: %s (%s)", e.what(), typeid(e).name());
        return;
    }
    log_line("launcher: file dialog closed (%s)", chosen.empty() ? "nothing chosen" : "file chosen");
    if (chosen.empty()) return;
    std::string problem;
    if (std::optional<GameDisc> disc = check_game_disc(chosen, problem)) {
        const std::u8string path = chosen.u8string();
        setting_save_text("disc_image", std::string(path.begin(), path.end()));
        disc_ = std::move(disc);
        disc_problem_.clear();
    } else {
        disc_problem_ = problem;
    }
}

// --- pages ---

void report_problem();

// Earlier versions kept the player's files in a hidden folder: moved only when the player says so.
void Launcher::move_data_row() {
    if (!old_data_in_use()) return;
    const Texts& t = T();
    if (status(false, t.move_heading, old_data_move_failed() ? t.move_failed : t.move_sub, t.move_button, "##move_data", true)) {
        restart_to_move_old_data();
    }
}

// Shown first at every start until the files have moved: a row among others is easy to miss.
void Launcher::page_move_data() {
    const Texts& t = T();
    title(t.move_title);
    lead(old_data_move_failed() ? t.move_failed : t.move_lead);
    if (big_button(t.move_now, "##move_now", true)) restart_to_move_old_data();
    if (small_button(t.move_later, ImVec2(origin_.x, origin_.y + cursor_), "##move_later")) {
        move_prompt_ = false;
        wizard_ = !disc_ || other_saves_;
        page_since_ = static_cast<float>(ImGui::GetTime());
    }
    cursor_ += px(52);
}

std::string date_text(std::filesystem::file_time_type time) {
    const std::time_t seconds = std::chrono::system_clock::to_time_t(
        std::chrono::time_point_cast<std::chrono::system_clock::duration>(std::chrono::clock_cast<std::chrono::system_clock>(time)));
    std::tm local{};
    localtime_s(&local, &seconds);
    char text[32] = {};
    std::strftime(text, sizeof(text), "%Y-%m-%d %H:%M", &local);
    return text;
}

// Saves in another data folder, asked once: nothing else is on the screen, so the game never starts without an answer.
void Launcher::page_other_saves() {
    const Texts& t = T();
    const OtherSaves& other = *other_saves_;
    title(t.saves_title);
    lead(other_saves_failed_ ? t.saves_failed : t.saves_lead);
    const std::u8string folder = other.folder.u8string();
    std::string facts = std::string(folder.begin(), folder.end()) + "\n" + t.saves_there + ": " + date_text(other.newest);
    if (other.any_here) facts += std::string("\n") + t.saves_here + ": " + date_text(other.newest_here);
    if (other.also_here) facts += std::string("\n") + t.saves_backup_note;
    lead(facts.c_str());
    if (big_button(t.saves_use, "##saves_use", true)) {
        if (use_other_saves(data_directory(), other)) {
            log_line("launcher: %zu saves copied from %s (%d were here too: kept in saves_backup)", other.saves.size(),
                     reinterpret_cast<const char*>(folder.c_str()), other.also_here);
            other_saves_done("The saves were copied from");
            return;
        }
        log_line("launcher: the saves in %s could not be copied", reinterpret_cast<const char*>(folder.c_str()));
        other_saves_failed_ = true;
    }
    if (small_button(t.saves_keep, ImVec2(origin_.x, origin_.y + cursor_), "##saves_keep")) {
        log_line("launcher: the saves in %s are left there", reinterpret_cast<const char*>(folder.c_str()));
        other_saves_done("The player went on without the saves in");
        return;
    }
    cursor_ += px(52);
}

void Launcher::other_saves_done(const char* answer) {
    const std::u8string folder = other_saves_->folder.u8string();
    other_saves_answered(data_directory(), std::string(answer) + " " + std::string(folder.begin(), folder.end()));
    other_saves_.reset();
    read_saves();
    wizard_ = !disc_;
    page_since_ = static_cast<float>(ImGui::GetTime());
    if (questions_only_ && disc_) play_ = done_ = true;
}

void Launcher::read_saves() {
    saves_here_ = saves_in(data_directory());
    saves_backups_ = saves_backups(data_directory());
}

// The player's backups of the saves. Not in the game's menu: the game has its files open.
void Launcher::saves_rows() {
    const Texts& t = T();
    const auto done = [](const char* format, const OtherSaves& backup) {
        char line[96];
        std::snprintf(line, sizeof(line), format, backup.folder.filename().string().c_str());
        return std::string(line);
    };
    if (!saves_here_.saves.empty()) {
        const std::string played = std::string(t.saves_here) + ": " + date_text(saves_here_.newest);
        if (button_row(t.saves_copy, saves_line_.empty() ? played.c_str() : saves_line_.c_str(), t.saves_copy_button, "##saves_copy")) {
            const bool copied = back_up_saves(data_directory());
            read_saves();
            saves_line_ = copied && !saves_backups_.empty() ? done(t.saves_copied, saves_backups_.front()) : t.saves_failed;
            restore_line_.clear();
            log_line("launcher: backup of the saves: %s", copied ? "made" : "failed");
        }
    }
    if (saves_backups_.empty()) return;
    row(t.saves_restore, restore_line_.empty() ? t.saves_restore_sub : restore_line_.c_str());
    std::vector<std::string> labels{t.saves_choose};
    for (const OtherSaves& backup : saves_backups_) labels.push_back(backup.folder.filename().string() + " \xC2\xB7 " + date_text(backup.newest));
    std::vector<const char*> items;
    for (const std::string& label : labels) items.push_back(label.c_str());
    int chosen = 0;
    if (combo("##saves_restore", items.data(), static_cast<int>(items.size()), &chosen) && chosen > 0) {
        const OtherSaves backup = saves_backups_[chosen - 1];
        const bool restored = use_other_saves(data_directory(), backup);
        read_saves();
        restore_line_ = restored ? done(t.saves_restored, backup) : t.saves_failed;
        saves_line_.clear();
        log_line("launcher: backup %s of the saves: %s", backup.folder.filename().string().c_str(), restored ? "restored" : "not restored");
    }
}

// The settings a PC like this one gets at the first start and from the Apply button, and a line saying which: the
// screen's resolution (720p on an integrated chip), its shape when wider than 16:9, 120 fps on a screen of 120 Hz with
// a card of its own, the sharp textures with 4 GB of its own memory. The rest stays as the player or the preset set it.
std::string Launcher::apply_auto() {
    const SystemInfo& pc = system_;
    if (pc.height <= 0) return {};
    const bool wide = wider_than_16_9(pc), integrated = !pc.dedicated && pc.height > 720;
    const int rate = pc.dedicated && pc.hz >= 119 ? 120 : 60;
    const bool sharp = pc.video_gigabytes() >= 4;
    set_setting("render_scale", integrated ? 1.5f : 0);
    set_setting("widescreen", wide ? 2.0f : 1.0f);
    set_setting("frame_rate", static_cast<float>(rate));
    set_setting("sharp_textures", sharp ? 1.0f : 0);
    char chosen[128], line[192];
    std::snprintf(chosen, sizeof(chosen), "%dp \xC2\xB7 %s \xC2\xB7 %d fps%s%s", integrated ? 720 : pc.height,
                  wide ? wide_name(pc) : "16:9", rate, sharp ? " \xC2\xB7 " : "", sharp ? T().sharp_short : "");
    log_line("launcher: automatic setup: %s", chosen);
    std::snprintf(line, sizeof(line), T().auto_done, chosen);
    return line;
}

// A row as in Settings: heading and detail on the left, the button (if any) flush right, the whole row lit when
// selected.
bool Launcher::button_row(const char* heading, const char* detail, const char* label, const char* id) {
    row(heading, detail, false, 170);
    const float top = origin_.y + cursor_;
    bool pressed = false;
    if (label) {
        const float x = origin_.x + panel_width_ - measure(body_bold_, px(18), label).x - px(28);
        pressed = small_button(label, ImVec2(x, top + px(6)), id);
    }
    focus_frame(ImVec2(origin_.x - px(24), top), ImVec2(origin_.x + panel_width_ + px(14), top + px(52) + row_extra_));
    cursor_ += px(58) + row_extra_;
    row_extra_ = 0;
    list_->AddLine(ImVec2(origin_.x, origin_.y + cursor_ - px(6)), ImVec2(origin_.x + panel_width_, origin_.y + cursor_ - px(6)),
                   fade(IM_COL32(255, 255, 255, 16)));
    return pressed;
}

// The picture's shape: the third only on a screen wider than 16:9 (or when already chosen), named as that screen is.
void Launcher::aspect_row(bool restart) {
    const Texts& t = T();
    row(t.aspect, t.aspect_sub, restart);
    const bool wide = wider_than_16_9(system_) || setting("widescreen") >= 2;
    const char* aspects[] = {"4:3", "16:9", wider_than_16_9(system_) ? wide_name(system_) : "21:9"};
    int aspect = std::clamp(static_cast<int>(setting("widescreen")), 0, wide ? 2 : 1);
    if (segmented("##aspect", aspects, wide ? 3 : 2, &aspect)) set_setting("widescreen", static_cast<float>(aspect));
}

void Launcher::page_play() {
    const Texts& t = T();
    title(t.ready);
    lead(t.ready_lead);
    update_row(false);
    move_data_row();
    if (crash_report_ready() && status(false, t.crash_heading, t.crash_sub, t.crash_button, "##crash_report")) report_problem();
    if (disc_) {
        if (status(true, t.disc_ok, "Spider-Man 2 \xC2\xB7 Xbox", t.change, "##disc")) choose_disc();
    } else if (status(false, t.disc_none, disc_problem_.empty() ? t.disc_none_sub : disc_problem_.c_str(), t.choose_iso, "##disc")) {
        choose_disc();
    }
    status(pad_connected_, pad_connected_ ? t.pad_on : t.pad_off, pad_connected_ ? t.pad_on_sub : t.pad_off_sub, nullptr, nullptr);
    char summary[160];
    const int preset = quality_preset();
    const char* quality = preset == 0 ? t.original : preset == 1 ? t.balanced : preset == 2 ? t.high : t.custom;
    std::snprintf(summary, sizeof(summary), "%s \xC2\xB7 %.0f fps \xC2\xB7 %s %s",
                  setting("widescreen") >= 2 ? "21:9" : setting("widescreen") != 0 ? "16:9" : "4:3",
                  setting("frame_rate") >= 120 ? 120.0f : setting("frame_rate") >= 60 ? 60.0f : 30.0f, t.quality, quality);
    if (status(true, summary, setting("effects") != 0 ? t.effects_sub : t.effects, t.edit, "##edit")) {
        page_ = Page::kSettings;
        page_since_ = static_cast<float>(ImGui::GetTime());
    }
    if (!system_line_.empty() && status(true, t.your_pc, system_line_.c_str(), t.edit, "##pc")) {
        page_ = Page::kSettings;
        settings_tab_ = 1;  // where the automatic setup is
        page_since_ = static_cast<float>(ImGui::GetTime());
    }
    cursor_ = std::max(cursor_, view_bottom_ - origin_.y - px(130));  // Play at the foot of the column
    if (big_button(t.play, "##play", disc_.has_value())) {
        if (disc_) {
            play_ = done_ = true;
        } else {
            choose_disc();
        }
    }
}

// The folder of the player's own skins in Explorer: made here, when asked for, with the template to copy.
void open_skins_folder() {
    const std::filesystem::path folder = data_directory() / "skins";
    std::error_code error;
    std::filesystem::create_directories(folder, error);
    if (!error) {
        std::filesystem::copy(program_directory() / kSkinTemplate, folder / kSkinTemplate,
                              std::filesystem::copy_options::recursive | std::filesystem::copy_options::skip_existing, error);
    }
    if (error) log_line("launcher: skins folder: %s", error.message().c_str());
    ShellExecuteW(nullptr, L"open", folder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

void Launcher::page_settings() {
    const Texts& t = T();
    const float now = static_cast<float>(ImGui::GetTime());
    const int tab_before = settings_tab_;
    title(t.settings);
    // Five short tabs: the Game tab held nine rows. The mouse's two are on the Controls page.
    const char* tab_labels[] = {t.tab_game, t.tab_display, t.tab_graphics, t.tab_effects, t.tab_audio};
    // LB and RB (L1 and R1), Q and E: the previous and next tab.
    if (rebinding_ < 0 && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId)) {
        const int step = key_pressed({ImGuiKey_GamepadL1, ImGuiKey_Q, ImGuiKey_PageUp})     ? 4
                         : key_pressed({ImGuiKey_GamepadR1, ImGuiKey_E, ImGuiKey_PageDown}) ? 1
                                                                                            : 0;
        if (step) {
            settings_tab_ = (settings_tab_ + step) % 5;
            if (!menu_has_focus_) focus_panel_ = true;
        }
    }
    tabs(tab_labels, 5, &settings_tab_);
    if (settings_tab_ != tab_before) tab_since_ = now;
    // The tab's content comes in like a page: fading, from a little to the right.
    const float tab_enter = ease_out((now - tab_since_) / 0.3f);
    const float panel_alpha = page_alpha_, origin_x = origin_.x;
    page_alpha_ *= tab_enter;
    g_alpha *= tab_enter;
    origin_.x += px(24) * (1 - tab_enter);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, g_alpha);
    if (settings_tab_ == 0) {
        row(t.game_language, t.game_language_sub, true);
        static const int kLanguages[] = {0, 1, 4, 3, 5, 6};
        const char* names[] = {t.like_windows, "English", "Fran\xC3\xA7" "ais", "Deutsch", "Espa\xC3\xB1ol", "Italiano"};
        int index = 0;
        for (int i = 0; i < 6; ++i) {
            if (static_cast<int>(setting("game_language")) == kLanguages[i]) index = i;
        }
        if (combo("##language", names, 6, &index)) set_setting("game_language", static_cast<float>(kLanguages[index]));
        row(in_language("Hero", "Eroe", "Her\xC3\xB3i", "H\xC3\xA9roe"),
            in_language("Only the look: every move stays", "Solo l'aspetto: le mosse restano tutte",
                        "S\xC3\xB3 a apar\xC3\xAAncia: os movimentos ficam", "Solo el aspecto: los movimientos se mantienen"));
        // The game's three costumes, the player's own skins (looked for again every 2 s: one copied there shows up without
        // a restart) and, in the launcher, their folder.
        static std::vector<std::string> folders;
        static ULONGLONG listed = 0;
        if (!listed || GetTickCount64() - listed > 2000) {
            listed = GetTickCount64();
            folders = hero_skins(hero_skin_places());
        }
        std::vector<const char*> skins = {"Spider-Man", "Peter Parker",
                                          in_language("Spider-Man (Unmasked)", "Spider-Man (senza maschera)",
                                                      "Spider-Man (sem m\xC3\xA1scara)", "Spider-Man (sin m\xC3\xA1scara)")};
        for (const std::string& folder : folders) skins.push_back(folder.c_str());
        const int own_end = static_cast<int>(skins.size());
        if (!in_game_) skins.push_back(in_language("Skins folder...", "Cartella delle skin...", "Pasta das skins...", "Carpeta de skins..."));
        int skin = std::clamp(static_cast<int>(setting("hero_skin")), 0, 2);
        const std::string chosen = setting_text("hero_skin_folder");
        for (size_t i = 0; i < folders.size(); ++i) {
            if (folders[i] == chosen) skin = static_cast<int>(3 + i);
        }
        if (combo("##hero_skin", skins.data(), static_cast<int>(skins.size()), &skin)) {
            if (skin == own_end) {
                open_skins_folder();
            } else if (skin < 3) {
                set_setting("hero_skin", static_cast<float>(skin));
                setting_save_text("hero_skin_folder", "");
            } else {
                setting_save_text("hero_skin_folder", folders[skin - 3]);
            }
        }
        row(t.time_of_day, t.time_of_day_sub, false, 450);
        static const float kHours[] = {-1, 6.5f, 12, 18, 22.5f};
        const char* times[] = {t.time_game, t.dawn, t.day, t.sunset, t.night};
        int time = 0;
        for (int i = 1; i < 5; ++i) {
            if (setting("time_of_day") == kHours[i]) time = i;
        }
        if (segmented("##time_of_day", times, 5, &time, nullptr, 450)) set_setting("time_of_day", kHours[time]);
        row(t.background_pause, t.background_pause_sub);
        const char* toggle[] = {t.off, t.on};
        int pause = setting("pause_in_background") != 0 ? 1 : 0;
        if (segmented("##background_pause", toggle, 2, &pause)) set_setting("pause_in_background", static_cast<float>(pause));
        row(t.rumble, t.rumble_sub);
        float rumble = setting("rumble");
        if (slider("##rumble", &rumble, 0, 100, "%.0f%%")) {
            set_setting("rumble", std::round(rumble));
            gamepad_set_rumble_scale(setting("rumble") / 100.0f);  // in the game, from its next request
        }
        if (!in_game_) saves_rows();
    } else if (settings_tab_ == 1) {
        if (system_.height > 0 &&
            button_row(t.auto_config, auto_line_.empty() ? system_line_.c_str() : auto_line_.c_str(), t.auto_apply, "##auto")) {
            auto_line_ = apply_auto();
        }
        aspect_row(true);
        row(t.field_of_view, t.field_of_view_sub);
        float view = setting("field_of_view");
        if (slider("##field_of_view", &view, 75, 130, "%.0f%%")) set_setting("field_of_view", std::round(view));
        row(t.window_mode, t.window_mode_sub);
        const char* modes[] = {t.windowed, t.fullscreen};
        int mode = nv2a_full_screen() ? 1 : 0;  // the window's own state: Alt+Enter and F11 change it too
        if (segmented("##mode", modes, 2, &mode)) {
            set_setting("fullscreen", static_cast<float>(mode));
            nv2a_set_full_screen(mode != 0);
        }
        const char* toggle[] = {t.off, t.on};
        char fps_detail[128];
        if (system_.hz > 0) std::snprintf(fps_detail, sizeof(fps_detail), t.fps_screen, system_.hz, system_.hz >= 119 ? 120 : 60);
        row(t.fps, system_.hz > 0 ? fps_detail : t.fps_sub, true);
        const char* rates[] = {"30", "60", "120"};
        static const float kRates[] = {30, 60, 120};
        int rate = setting("frame_rate") >= 120 ? 2 : setting("frame_rate") >= 60 ? 1 : 0;
        if (segmented("##fps", rates, 3, &rate)) set_setting("frame_rate", kRates[rate]);
        row(t.vsync, t.vsync_sub, true);
        int vsync = setting("vsync") != 0 ? 1 : 0;
        if (segmented("##vsync", toggle, 2, &vsync)) set_setting("vsync", static_cast<float>(vsync));
        row(t.fps_counter, t.fps_counter_sub);
        int counter = setting("fps_counter") != 0 ? 1 : 0;
        if (segmented("##fps_counter", toggle, 2, &counter)) set_setting("fps_counter", static_cast<float>(counter));
    } else if (settings_tab_ == 2) {
        row(t.quality, t.quality_sub, true);
        const char* qualities[] = {t.original, t.balanced, t.high};
        int preset = quality_preset();
        if (segmented("##quality", qualities, 3, &preset)) apply_quality(preset);
        // Upscaling, as games have it: Off, or DLSS; with DLSS a second row for its profile, which sets the
        // drawn resolution instead of the internal resolution row.
        const int ready = dlss_ready_.load();
        int upscaler = setting("upscaler") == 2 && ready == 1 ? 1 : 0;
        if (ready != -2) {
            row(t.upscaling, ready < 0 ? t.upscaling_checking : ready == 0 ? t.upscaling_missing : t.upscaling_sub, true);
            const char* upscalers[] = {t.off, "DLSS"};
            if (segmented("##upscaler", upscalers, ready == 1 ? 2 : 1, &upscaler)) set_setting("upscaler", upscaler ? 2.0f : 0.0f);
        }
        MONITORINFO monitor{sizeof(MONITORINFO)};
        GetMonitorInfoW(MonitorFromWindow(window_, MONITOR_DEFAULTTOPRIMARY), &monitor);
        const long screen = std::clamp<long>(monitor.rcMonitor.bottom - monitor.rcMonitor.top, 480, 2160);
        if (upscaler == 1) {
            int profile = std::clamp(static_cast<int>(setting("upscaler_quality")), 0, 3);
            char drawn[96];
            std::snprintf(drawn, sizeof(drawn), t.profile_sub, static_cast<int>(screen / kProfileRatio[profile]), static_cast<int>(screen));
            row(t.profile, drawn, true);
            const char* profiles[] = {t.profile_dlaa, t.profile_quality, t.profile_balanced, t.profile_performance};
            if (combo("##profile", profiles, 4, &profile)) set_setting("upscaler_quality", static_cast<float>(profile));
        } else {
            row(t.scale, t.scale_sub, true);
            char screen_lines[16];
            std::snprintf(screen_lines, sizeof(screen_lines), "%ldp", screen);
            // Up to the screen's lines, and one more, as supersampling, on a card of its own; the current choice stays.
            const int chosen = resolution_index(setting("render_scale"));
            const long lines_on_screen = system_.height > 0 ? system_.height : screen;
            char labels[kResolutionCount][48];
            const char* names[kResolutionCount];
            int shown[kResolutionCount], count = 0, current = 0;
            bool above = false;
            for (int i = 0; i < kResolutionCount; ++i) {
                const bool fits = kResolutions[i].scale <= 0 || kResolutions[i].scale * 480 <= lines_on_screen + 8;
                const bool super = !fits && system_.dedicated && !above;
                if (!fits && !super && i != chosen) continue;
                above |= !fits;
                std::snprintf(labels[count], sizeof(labels[count]), "%s \xC2\xB7 %s%s%s", kResolutions[i].name,
                              kResolutions[i].lines ? kResolutions[i].lines : screen_lines, super ? " \xC2\xB7 " : "",
                              super ? t.supersampling : "");
                names[count] = labels[count];
                if (i == chosen) current = count;
                shown[count++] = i;
            }
            if (combo("##scale", names, count, &current)) set_setting("render_scale", kResolutions[shown[current]].scale);
        }
        row(t.anisotropy, nullptr);  // applies at once (xport 0.2.13)
        const char* levels[] = {"1x", "4x", "8x", "16x"};
        static const float kLevels[] = {1, 4, 8, 16};
        int level = 0;
        for (int i = 0; i < 4; ++i) {
            if (setting("anisotropy") >= kLevels[i]) level = i;
        }
        if (segmented("##anisotropy", levels, 4, &level)) set_setting("anisotropy", kLevels[level]);
        row(t.gpu_vertices, t.gpu_vertices_sub);
        const char* toggle[] = {t.off, t.on};
        int gpu = setting("gpu_vertices") != 0 ? 1 : 0;
        if (segmented("##gpu", toggle, 2, &gpu)) set_setting("gpu_vertices", static_cast<float>(gpu));
        row(t.sharp_2d, t.sharp_2d_sub, true);
        int sharp = setting("sharp_2d") != 0 ? 1 : 0;
        if (segmented("##sharp_2d", toggle, 2, &sharp)) set_setting("sharp_2d", static_cast<float>(sharp));
        row(t.sharp_textures, t.sharp_textures_sub, true);
        int sharp_scene = setting("sharp_textures") != 0 ? 1 : 0;
        if (segmented("##sharp_textures", toggle, 2, &sharp_scene)) set_setting("sharp_textures", static_cast<float>(sharp_scene));
        row(t.draw_distance, t.draw_distance_sub, true);
        float distance = setting("draw_distance");
        if (slider("##draw_distance", &distance, 100, 300, "%.0f%%")) set_setting("draw_distance", std::round(distance / 25) * 25);
        row(t.hud_aspect, t.hud_aspect_sub);
        int round_hud = setting("hud_aspect") != 0 ? 1 : 0;
        if (segmented("##hud_aspect", toggle, 2, &round_hud)) set_setting("hud_aspect", static_cast<float>(round_hud));
        row(t.letterbox, t.letterbox_sub);
        int bars = setting("letterbox") != 0 ? 1 : 0;
        if (segmented("##letterbox", toggle, 2, &bars)) set_setting("letterbox", static_cast<float>(bars));
        row(t.motion_blur, t.motion_blur_sub);
        int blur = setting("motion_blur") != 0 ? 1 : 0;
        if (segmented("##motion_blur", toggle, 2, &blur)) set_setting("motion_blur", static_cast<float>(blur));
    } else if (settings_tab_ == 3) {
        // The player's screen, apart from the effects' looks, which leave them alone.
        row(t.gamma, t.gamma_sub);
        float gamma = setting("gamma");
        if (slider("##gamma", &gamma, 0.8f, 1.4f, "%.2f")) set_setting("gamma", std::round(gamma * 100) / 100);
        row(t.brightness, t.brightness_sub);
        float brightness = setting("brightness");
        if (slider("##brightness", &brightness, 80, 120, "%.0f%%")) set_setting("brightness", std::round(brightness));
        // Two ready-made looks and a custom one. Original: the Xbox's picture. Enhanced: the modern effects. Custom
        // (setting effects_advanced): every value by itself, in two columns so that the page stays on screen.
        row(t.effects_style, t.effects_style_sub, false, 330);
        const char* styles[] = {t.original_effects, t.enhanced, t.custom_effects};
        const bool modern = setting("effects") != 0;
        int style = setting("effects_advanced") != 0 ? 2 : modern ? 1 : 0;
        if (segmented("##effects_style", styles, 3, &style, nullptr, 330)) {
            set_setting("effects_advanced", style == 2 ? 1.0f : 0.0f);
            if (style != 2) {
                set_setting("effects", style == 1 ? 1.0f : 0.0f);
                renderer_set_effects(style == 1);
            }
        }
        const bool advanced = style == 2;
        struct Slider {
            const char* label;
            const char* key;
            float minimum, maximum;
        };
        const Slider sliders[] = {
            {t.sharpen, "sharpen", 0, 1},           {t.bloom, "bloom", 0, 1},
            {t.bloom_threshold, "bloom_threshold", 0, 1}, {t.saturation, "saturation", 0.5f, 1.5f},
            {t.contrast, "contrast", 0.8f, 1.3f},   {t.vignette, "vignette", 0, 0.5f},
            {t.occlusion, "ambient_occlusion", 0, 1}, {t.occlusion_radius, "ambient_occlusion_radius", 0.5f, 2},
        };
        const size_t shown = advanced ? std::size(sliders) : 0;
        const float gap = px(28), column = (panel_width_ - gap) / 2;
        for (size_t i = 0; i < shown; ++i) {
            const Slider& s = sliders[i];
            if (i > 0 && i % 2 == 0) cursor_ += px(54);
            if (i % 2 == 0) enter_item();
            const ImVec2 at(origin_.x + static_cast<float>(i % 2) * (column + gap), origin_.y + cursor_ + px(2));
            float value = setting(s.key);
            char id[48];
            std::snprintf(id, sizeof(id), "##%s", s.key);
            if (compact_slider(s.label, id, &value, s.minimum, s.maximum, at, column)) {
                set_setting(s.key, std::round(value * 100) / 100);
            }
        }
        if (shown) cursor_ += px(58);
    } else {
        row(t.volume, nullptr);
        float volume = setting("volume");
        if (slider("##volume", &volume, 0, 100, "%.0f")) set_setting("volume", std::round(volume));
        if (!in_game_) {  // no launcher music in the game
            row(t.music_volume, t.music_volume_sub);
            float music = setting("launcher_music");
            if (slider("##launcher_music", &music, 0, 100, "%.0f")) set_setting("launcher_music", std::round(music));
        }
    }
    cursor_ += px(8);
    ImVec2 defaults_size;
    if (small_button(t.defaults, ImVec2(origin_.x, origin_.y + cursor_), "##defaults", &defaults_size)) {
        for (const char* key : {"game_language", "hero_skin", "frame_rate", "vsync", "time_of_day", "volume", "launcher_music", "pause_in_background",
                                "rumble", "gamma", "brightness", "mouse_look", "mouse_sensitivity", "mouse_invert", "mouse_camera_hold",
                                "widescreen", "fullscreen", "fps_counter", "render_scale", 
                                "anisotropy", "gpu_vertices", "sharp_2d", "sharp_textures", "draw_distance", "hud_aspect", "field_of_view",
                                "letterbox", "motion_blur", "effects", "sharpen", "bloom",
                                "bloom_threshold", "saturation", "contrast", "vignette",
                                "effects_advanced", "ambient_occlusion", "ambient_occlusion_radius"}) {
            set_setting(key, setting_default(key));
        }
        setting_save_text("hero_skin_folder", "");
        nv2a_set_full_screen(setting("fullscreen") != 0);
        renderer_set_effects(setting("effects") != 0);
    }
    if (in_game_ && restart_pending()) {
        const ImVec2 at(origin_.x + defaults_size.x + px(14), origin_.y + cursor_);
        if (small_button(t.restart_now, at, "##restart")) restart_game();
    }
    cursor_ += px(48);
    ImGui::PopStyleVar();
    g_alpha = page_alpha_ = panel_alpha;
    origin_.x = origin_x;
}

void Launcher::page_controls() {
    const Texts& t = T();
    title(t.controls);
    lead(t.controls_lead);
    const int captured = g_captured_key.exchange(0);
    if (rebinding_ >= 0 && captured) {
        if (captured > 0) bind_key(static_cast<PadInput>(rebinding_), captured);  // -1: Esc, cancelled
        rebinding_ = -1;
    }
    if (rebinding_ >= 0 && (ImGui::IsMouseClicked(0) || ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight))) {  // a click elsewhere or B
        g_capturing = false;
        rebinding_ = -1;
        cancel_frame_ = ImGui::GetFrameCount();
    }
    if (rebinding_ >= 0 && ImGui::GetTime() - rebinding_since_ > 6) {  // forgotten
        g_capturing = false;
        rebinding_ = -1;
    }
    const float row_height = px(31), column = panel_width_ / 2 + px(10);
    // Tabs: the page is taller than the window with all the lists.
    const char* tab_labels[] = {t.keyboard_keys, t.tab_mouse, t.pad_tab, t.pc_keys};
    const int tab_before = controls_tab_;
    tabs(tab_labels, 4, &controls_tab_);
    if (controls_tab_ != tab_before) {
        rebinding_ = pad_rebinding_ = -1;
        g_capturing = false;
    }
    if (controls_tab_ == 0) {
        page_keyboard_keys(row_height, column);
    } else if (controls_tab_ == 1) {
        const char* toggle[] = {t.off, t.on};
        // Mouse look and its speed (issue 4: the speed was only in sm2port.ini).
        row(t.mouse_look, t.mouse_look_sub);
        int look = setting("mouse_look") != 0 ? 1 : 0;
        if (segmented("##mouse_look", toggle, 2, &look)) set_setting("mouse_look", static_cast<float>(look));
        row(t.mouse_speed, t.mouse_speed_sub);
        float speed = setting("mouse_sensitivity");
        if (slider("##mouse_sensitivity", &speed, 0.25f, 3, "%.2fx")) set_setting("mouse_sensitivity", std::round(speed * 20) / 20);
        row(t.mouse_invert, t.mouse_invert_sub);
        int invert = setting("mouse_invert") != 0 ? 1 : 0;
        if (segmented("##mouse_invert", toggle, 2, &invert)) set_setting("mouse_invert", static_cast<float>(invert));
        // How long the camera stays where the mouse left it (issue 14: only in sm2port.ini, and with no "never"). A time
        // of the player's own in the file stays, named in the middle choice.
        row(t.camera_back, t.camera_back_sub);
        const float hold = setting("mouse_camera_hold");
        static float seconds = setting_default("mouse_camera_hold");
        if (hold > 0) seconds = hold;
        char after[32];
        std::snprintf(after, sizeof(after), t.camera_back_after, seconds);
        const char* returns[] = {t.camera_back_now, after, t.camera_back_never};
        int back = hold < 0 ? 2 : hold > 0 ? 1 : 0;
        if (segmented("##mouse_camera_hold", returns, 3, &back)) set_setting("mouse_camera_hold", back == 0 ? 0 : back == 1 ? seconds : -1);
    } else if (controls_tab_ == 2) {
        page_pad_buttons(row_height, column);
    } else {
        page_system_keys(row_height);
    }
}

void Launcher::page_keyboard_keys(float row_height, float column) {
    const Texts& t = T();
    // In groups, two columns each.
    struct Group {
        const char* heading;
        std::vector<PadInput> inputs;
    };
    const Group groups[] = {
        {t.group_move, {PadInput::kMoveUp, PadInput::kMoveDown, PadInput::kMoveLeft, PadInput::kMoveRight}},
        {t.group_camera, {PadInput::kLookUp, PadInput::kLookDown, PadInput::kLookLeft, PadInput::kLookRight}},
        {t.group_actions, {PadInput::kA, PadInput::kX, PadInput::kB, PadInput::kY, PadInput::kGrab,
                           PadInput::kRightTrigger, PadInput::kLeftTrigger, PadInput::kWebZip, PadInput::kWhite,
                           PadInput::kBlack, PadInput::kLeftThumb, PadInput::kRightThumb}},
        {t.group_menu, {PadInput::kStart, PadInput::kBack, PadInput::kDpadUp, PadInput::kDpadDown, PadInput::kDpadLeft,
                        PadInput::kDpadRight}},
    };
    for (const Group& group : groups) {
        text(body_bold_, px(14), ImVec2(origin_.x, origin_.y + cursor_ + px(4)), kDim, group.heading);
        cursor_ += px(24);
        const int count = static_cast<int>(group.inputs.size());
        for (int n = 0; n < count; ++n) {
            const int i = static_cast<int>(group.inputs[n]);
            const KeyBinding& binding = key_binding(group.inputs[n]);
            const float x = origin_.x + (n % 2 ? column : 0.0f), y = origin_.y + cursor_ + row_height * static_cast<float>(n / 2);
            const float cell = panel_width_ / 2 - px(10);
            const float icon_h = px(22), icon_w = pad_icon(list_, binding.button, ImVec2(0, 0), icon_h, false);
            pad_icon(list_, binding.button, ImVec2(x + (px(70) - icon_w) / 2, y + (row_height - icon_h) / 2), icon_h);
            const bool waiting = rebinding_ == i;
            const std::string key = waiting ? t.press_key : key_name(bound_key(static_cast<PadInput>(i)));
            const ImVec2 key_size = measure(body_bold_, px(16), key.c_str());
            const ImVec2 box_a(x + cell - std::max(px(60), key_size.x + px(18)), y + px(3)), box_b(x + cell, y + row_height - px(3));
            list_->PushClipRect(ImVec2(x + px(80), y), ImVec2(box_a.x - px(6), y + row_height), true);  // never under the key box
            text(body_, px(15), ImVec2(x + px(80), y + px(8)), kInk,
                 row_label(binding.button, in_language(binding.english, binding.italian, binding.portuguese, binding.spanish)).c_str());
            list_->PopClipRect();
            ImGui::SetCursorScreenPos(box_a);
            ImGui::PushID(i);
            claim_focus();
            if (ImGui::InvisibleButton("##key", ImVec2(box_b.x - box_a.x, box_b.y - box_a.y), kNavigable)) {
                rebinding_ = i;
                rebinding_since_ = static_cast<float>(ImGui::GetTime());
                g_captured_key = 0;
                g_capturing = true;
            }
            const float hot = anim(ImGui::GetItemID(), ImGui::IsItemHovered() || ImGui::IsItemFocused() || waiting);
            if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            focus_frame(box_a, box_b);
            ImGui::PopID();
            list_->AddRectFilled(box_a, box_b, fade(mix(IM_COL32(255, 255, 255, 14), kRed, hot * (waiting ? 0.8f : 0.35f))));
            text(body_bold_, px(16), ImVec2(box_b.x - key_size.x - px(9), y + (row_height - key_size.y) / 2), kInk, key.c_str());
        }
        cursor_ += row_height * static_cast<float>((count + 1) / 2) + px(4);
    }
    cursor_ += px(8);
    if (small_button(t.reset_keys, ImVec2(origin_.x, origin_.y + cursor_), "##reset_keys")) reset_key_bindings();
    cursor_ += px(52);
}

// The controller's buttons: each game button with the button of the PC's controller that gives it, chosen by pressing
// it (poll_gamepads catches the press).
void Launcher::page_pad_buttons(float row_height, float column) {
    const Texts& t = T();
    const ImVec2 lead_size = measure(body_, px(16), t.pad_lead, panel_width_);
    text(body_, px(16), ImVec2(origin_.x, origin_.y + cursor_), kDim, t.pad_lead, panel_width_);
    cursor_ += lead_size.y + px(12);
    if (pad_rebinding_ >= 0 && pad_captured_ >= 0) {
        bind_pad_button(static_cast<PadButton>(pad_rebinding_), static_cast<PadButton>(pad_captured_));
        pad_rebinding_ = -1;
    }
    if (pad_rebinding_ >= 0 && (ImGui::IsKeyPressed(ImGuiKey_Escape) || ImGui::GetTime() - pad_rebinding_since_ > 6)) {
        pad_rebinding_ = -1;
    }
    for (int i = 0; i < kPadButtons; ++i) {
        const PadButtonBinding& game = pad_button_binding(static_cast<PadButton>(i));
        const PadButtonBinding& source = pad_button_binding(pad_button_source(static_cast<PadButton>(i)));
        const float x = origin_.x + (i % 2 ? column : 0.0f), y = origin_.y + cursor_ + row_height * static_cast<float>(i / 2);
        const float cell = panel_width_ / 2 - px(10);
        const float icon_h = px(22), icon_w = pad_icon(list_, game.icon, ImVec2(0, 0), icon_h, false);
        pad_icon(list_, game.icon, ImVec2(x + (px(70) - icon_w) / 2, y + (row_height - icon_h) / 2), icon_h);
        const bool waiting = pad_rebinding_ == i;
        const float source_w = waiting ? measure(body_bold_, px(14), t.press_pad).x : pad_icon(list_, source.icon, ImVec2(0, 0), icon_h, false);
        const ImVec2 box_a(x + cell - std::max(px(60), source_w + px(18)), y + px(3)), box_b(x + cell, y + row_height - px(3));
        list_->PushClipRect(ImVec2(x + px(80), y), ImVec2(box_a.x - px(6), y + row_height), true);
        text(body_, px(15), ImVec2(x + px(80), y + px(7)), kInk,
             row_label(game.icon, in_language(game.english, game.italian, game.portuguese, game.spanish)).c_str());
        list_->PopClipRect();
        ImGui::SetCursorScreenPos(box_a);
        ImGui::PushID(1000 + i);
        claim_focus();
        if (ImGui::InvisibleButton("##pad", ImVec2(box_b.x - box_a.x, box_b.y - box_a.y), kNavigable)) {
            pad_rebinding_ = i;
            pad_rebinding_since_ = static_cast<float>(ImGui::GetTime());
            pad_captured_ = -1;
        }
        const float hot = anim(ImGui::GetItemID(), ImGui::IsItemHovered() || ImGui::IsItemFocused() || waiting);
        if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        focus_frame(box_a, box_b);
        ImGui::PopID();
        list_->AddRectFilled(box_a, box_b, fade(mix(IM_COL32(255, 255, 255, 14), kRed, hot * (waiting ? 0.8f : 0.35f))));
        if (waiting) {
            const ImVec2 size = measure(body_bold_, px(14), t.press_pad);
            text(body_bold_, px(14), ImVec2(box_b.x - size.x - px(9), y + (row_height - size.y) / 2), kInk, t.press_pad);
        } else {
            pad_icon(list_, source.icon, ImVec2(box_b.x - source_w - px(9), y + (row_height - icon_h) / 2), icon_h);
        }
    }
    cursor_ += row_height * static_cast<float>((kPadButtons + 1) / 2) + px(12);
    if (small_button(t.reset_pad, ImVec2(origin_.x, origin_.y + cursor_), "##reset_pad")) reset_pad_buttons();
    cursor_ += px(52);
}

// The port's own keys, not rebindable.
void Launcher::page_system_keys(float row_height) {
    const Texts& t = T();
    const char* enter = in_language("Enter", "Invio", "Enter", "Intro");
    char alt_enter[32];
    std::snprintf(alt_enter, sizeof(alt_enter), "F11 \xC2\xB7 Alt+%s", enter);
    char navigation[48];
    std::snprintf(navigation, sizeof(navigation), "%s \xC2\xB7 %s \xC2\xB7 Esc \xC2\xB7 Q E", in_language("Arrows", "Frecce", "Setas", "Flechas"), enter);
    const std::string menu_keys = pad_text("F1 \xC2\xB7 Back+Start"), pad_keys = pad_text(t.pad_keys);
    const char* system[][2] = {{menu_keys.c_str(), t.menu_key}, {alt_enter, t.full_screen_key}, {"F10", t.effects_key},
                               {"F7", t.hide_hud_key}, {navigation, t.launcher_keys}, {pad_keys.c_str(), t.pad_menu_keys}};
    for (const auto& [keys, action] : system) {
        const ImVec2 size = measure(body_bold_, px(16), keys);
        const ImVec2 a(origin_.x, origin_.y + cursor_ + px(3));
        list_->AddRectFilled(a, ImVec2(a.x + size.x + px(18), a.y + row_height - px(6)), fade(IM_COL32(255, 255, 255, 14)));
        text(body_bold_, px(16), ImVec2(a.x + px(9), a.y + (row_height - px(6) - size.y) / 2), kInk, keys);
        text(body_, px(17), ImVec2(a.x + size.x + px(32), origin_.y + cursor_ + px(7)), kInk, action);
        cursor_ += row_height;
    }
    cursor_ += px(10);
    const ImVec2 note = measure(body_, px(16), t.pads_note, panel_width_);
    text(body_, px(16), ImVec2(origin_.x, origin_.y + cursor_), kDim, t.pads_note, panel_width_);
    cursor_ += note.y + px(8);
}

// The update notice: on the first page only when there is a newer version, on About always. An installed copy
// (the setup's uninstaller next to sm2.exe) downloads and checks the new installer, which the player then starts; where
// that cannot be done or fails, the browser downloads it. A portable copy opens the release page.
void Launcher::update_row(bool always) {
    const Texts& t = T();
    int state, download;
    std::string version, url, setup_url;
    {
        std::lock_guard<std::mutex> lock(updates_.mutex);
        state = updates_.state;
        download = updates_.download;
        version = updates_.version;
        url = updates_.url;
        setup_url = updates_.setup_url;
    }
    if (setting("check_updates") == 0 || state == 3 || (!always && state != 2)) return;
    if (state != 2) {
        status(true, state == 0 ? t.checking : t.up_to_date, "", nullptr, nullptr);
        return;
    }
    char found[96];
    std::snprintf(found, sizeof(found), t.update_found, version.c_str());
    const bool by_setup = installed_copy() && !setup_url.empty();
    const bool here = self_update() && download != 3;
    if (download == 1) {
        status(false, t.downloading, found, nullptr, nullptr, true);
    } else if (download == 2) {
        if (status(true, t.update_ready, found, t.update_install_small, "##update")) install_requested_ = true;
    } else if (status(false, download == 3 ? t.update_failed : found,
                      here ? t.update_install_sub : by_setup ? t.update_browser_sub : t.update_sub,
                      by_setup ? t.update_now : t.open, "##update", download != 3)) {
        if (here) {
            start_update_download();
        } else {
            ShellExecuteA(nullptr, "open", (by_setup ? setup_url : url).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        }
    }
}

// A newer release is known: the first page and the guide show the notice at the top, the side menu marks About.
bool Launcher::update_available() {
    if (setting("check_updates") == 0) return false;
    std::lock_guard<std::mutex> lock(updates_.mutex);
    return updates_.state == 2;
}

// Installed with the setup (its uninstaller next to sm2.exe), or SM2_UPDATE_TEST.
bool Launcher::installed_copy() {
    std::error_code ignored;
    return update_test() || (!portable_mode() && std::filesystem::exists(program_directory() / "unins000.exe", ignored));
}

// Whether the launcher itself can download and start the update: an installed copy of a signed program, a release with
// its installer and SHA256SUMS. Never from the game's menu: the setup would replace what is running.
bool Launcher::self_update() {
    if (in_game_ || !installed_copy()) return false;
    std::lock_guard<std::mutex> lock(updates_.mutex);
    return updates_.can_install && !updates_.setup_url.empty() && !updates_.sums_url.empty();
}

void Launcher::start_update_download() {
    {
        std::lock_guard<std::mutex> lock(updates_.mutex);
        if (updates_.download == 1) return;
        updates_.download = 1;
        updates_.received = updates_.size = 0;
    }
    if (download_thread_.joinable()) download_thread_.join();  // an earlier one, finished
    updates_.cancel = false;
    download_thread_ = std::thread(download_update, &updates_);
}

// The player pressed Install: the installer, which waited in %TEMP%, is checked again and started, and the launcher
// closes so that it can replace the program's files. Should Windows refuse to start it, Explorer shows it instead.
// Called between frames: ShellExecute sends messages to our window, whose thread waits for the UI lock a frame holds.
void Launcher::install_update() {
    std::filesystem::path setup;
    {
        std::lock_guard<std::mutex> lock(updates_.mutex);
        setup = updates_.setup_file;
    }
    if (!same_publisher(setup, program_file())) {
        log_line("launcher: update: the saved installer no longer passes the check");
        std::lock_guard<std::mutex> lock(updates_.mutex);
        updates_.download = 3;
        return;
    }
    const HINSTANCE started = ShellExecuteW(window_, L"open", setup.c_str(), nullptr, setup.parent_path().c_str(), SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR>(started) <= 32) {
        const std::wstring argument = L"/select,\"" + setup.wstring() + L"\"";
        ShellExecuteW(nullptr, L"open", L"explorer.exe", argument.c_str(), nullptr, SW_SHOWNORMAL);
    }
    log_line("launcher: update: %s the installer, closing", reinterpret_cast<INT_PTR>(started) > 32 ? "started" : "showing");
    done_ = true;
}

// The new version's notice, over the first page once per start: what is new, then Update (the download with its
// progress, then Install; or the browser's download) or the release page (a portable copy), or Later.
void Launcher::page_update() {
    const Texts& t = T();
    int download;
    uint64_t received, size;
    std::string version, url, setup_url;
    std::vector<std::string> points;
    {
        std::lock_guard<std::mutex> lock(updates_.mutex);
        download = updates_.download;
        received = updates_.received, size = updates_.size;
        version = updates_.version, url = updates_.url, setup_url = updates_.setup_url;
        points = updates_.points;
    }
    title(t.update_title);
    char line[256];
    std::snprintf(line, sizeof(line), t.update_lead, version.c_str());
    lead(line);
    for (const std::string& point : points) {
        const float wrap = panel_width_ - px(24);
        const ImVec2 at(origin_.x, origin_.y + cursor_), point_size = measure(body_, px(18), point.c_str(), wrap);
        list_->AddRectFilled(ImVec2(at.x + px(2), at.y + px(9)), ImVec2(at.x + px(9), at.y + px(16)), fade(kRed));
        text(body_, px(18), ImVec2(at.x + px(24), at.y), kInk, point.c_str(), wrap);
        cursor_ += point_size.y + px(10);
    }
    cursor_ += px(8);
    if (download == 1) {
        std::snprintf(line, sizeof(line), t.update_progress, received / 1048576.0, size / 1048576.0);
        status(false, t.downloading, size ? line : "", nullptr, nullptr, true);
        if (size) {  // the bar under the row
            const float y = origin_.y + cursor_ - px(14), fraction = std::min(1.0f, static_cast<float>(received) / size);
            list_->AddRectFilled(ImVec2(origin_.x, y), ImVec2(origin_.x + panel_width_, y + px(4)), fade(IM_COL32(255, 255, 255, 30)));
            list_->AddRectFilled(ImVec2(origin_.x, y), ImVec2(origin_.x + panel_width_ * fraction, y + px(4)), fade(kRed));
        }
        return;  // no Later while it downloads: the download goes on in any case
    }
    if (download == 2) {
        if (big_button(t.update_install, "##update_install", true)) install_requested_ = true;
        lead(t.update_install_note);
    } else {
        if (download == 3) status(false, t.update_failed, "", nullptr, nullptr);
        const bool installed = installed_copy();
        if (download != 3 && self_update()) {
            if (big_button(t.update_big, "##update_big", true)) start_update_download();
        } else if (installed && !setup_url.empty()) {
            if (big_button(t.update_big, "##update_big", true)) ShellExecuteA(nullptr, "open", setup_url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            lead(t.update_browser_note);
        } else {
            if (big_button(t.update_page, "##update_page", true)) ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            if (!installed) lead(t.update_portable_note);
        }
    }
    if (small_button(t.update_later, ImVec2(origin_.x, origin_.y + cursor_), "##update_later")) {
        update_prompt_ = false;
        page_since_ = static_cast<float>(ImGui::GetTime());
    }
    cursor_ += px(52);
}

// sm2port.log selected in Explorer, or the report of a crash when there is a new one.
void show_log() {
    const std::filesystem::path file = crash_report_ready() ? crash_report_path() : log_directory() / "sm2port.log";
    const std::wstring argument = L"/select,\"" + file.wstring() + L"\"";
    ShellExecuteW(nullptr, L"open", L"explorer.exe", argument.c_str(), nullptr, SW_SHOWNORMAL);
}

// The issue form (.github/ISSUE_TEMPLATE/bug_report.yml) takes its fields from the address: the version, and the
// machine as the log's first lines describe it; the log to attach is shown too. Sending stays with the player, signed
// in on GitHub.
void report_problem() {
    std::string system;
    if (std::FILE* file = _wfopen((log_directory() / "sm2port.log").c_str(), L"r")) {
        char line[512];
        for (int i = 0; i < 80 && std::fgets(line, sizeof(line), file); ++i) {
            line[std::strcspn(line, "\r\n")] = 0;
            const char* text = without_stamp(line);
            if (std::strncmp(text, "host: ", 6) != 0 || std::strstr(text, "(software)")) continue;
            std::string host = text + 6;
            // Windows' version texts reach the log in the ANSI code page ("Microsoft® Windows®"), and GitHub answers an
            // address that is not UTF-8 with HTTP 400 (mc3port discussion 44): such a line is made UTF-8 here.
            if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, host.c_str(), -1, nullptr, 0)) {
                wchar_t wide[512] = {};
                char converted[1536] = {};
                MultiByteToWideChar(CP_ACP, 0, host.c_str(), -1, wide, 512);
                WideCharToMultiByte(CP_UTF8, 0, wide, -1, converted, sizeof(converted), nullptr, nullptr);
                host = converted;
            }
            if (!system.empty()) system += "; ";
            system += host;
        }
        std::fclose(file);
    }
    const auto encode = [](const std::string& text) {
        std::string encoded;
        for (const unsigned char c : text) {
            char escape[4];
            std::snprintf(escape, sizeof(escape), "%%%02X", c);
            encoded += std::isalnum(c) || std::strchr("-._~", c) ? std::string(1, static_cast<char>(c)) : escape;
        }
        return encoded;
    };
    const std::string url = std::string("https://github.com/") + kRepository +
                            "/issues/new?template=bug_report.yml&version=" + encode(SM2PORT_VERSION) +
                            "&system=" + encode(system);
    ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    show_log();
}

void Launcher::page_about() {
    const Texts& t = T();
    title(t.about);
    lead(t.about_lead);
    update_row(true);
    char heading[64];
    std::snprintf(heading, sizeof(heading), "sm2port %s", SM2PORT_VERSION);
    if (status(true, heading, t.credits, "GitHub", "##github")) {
        ShellExecuteA(nullptr, "open", (std::string("https://github.com/") + kRepository).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }
    if (status(true, t.logs, t.logs_sub, t.open, "##logs")) show_log();
    if (status(true, t.report, t.report_sub, t.open, "##report")) report_problem();
    // Never needed to play, and it buys nothing (README, "Supporting the project"): a row among the others, no reminders.
    if (status(true, t.support, t.support_sub, "Ko-fi", "##kofi")) {
        ShellExecuteA(nullptr, "open", "https://ko-fi.com/sicksartori", nullptr, nullptr, SW_SHOWNORMAL);
    }
    cursor_ += px(8);
    const ImVec2 size = measure(body_, px(16), t.legal, panel_width_);
    text(body_, px(16), ImVec2(origin_.x, origin_.y + cursor_), kDim, t.legal, panel_width_);
    cursor_ += size.y + px(10);
}

void Launcher::page_wizard() {
    if (move_prompt_) {
        page_move_data();
        return;
    }
    if (other_saves_) {
        page_other_saves();
        return;
    }
    const Texts& t = T();
    steps(wizard_step_, 2);
    if (wizard_step_ == 0) {
        title(t.welcome);
        lead(t.welcome_lead);
        update_row(false);
        move_data_row();
        if (disc_) {
            if (status(true, t.disc_ok, "Spider-Man 2 \xC2\xB7 Xbox", t.change, "##disc")) choose_disc();
        } else {  // the big button below chooses it: no second one in the row, the whole width for its text
            status(false, t.disc_none, disc_problem_.empty() ? t.disc_none_sub : disc_problem_.c_str(), nullptr, nullptr);
        }
        if (big_button(disc_ ? t.next : t.choose_iso, "##next", disc_.has_value())) {
            if (disc_) {
                wizard_step_ = 1;
                page_since_ = static_cast<float>(ImGui::GetTime());
            } else {
                choose_disc();
            }
        }
    } else if (wizard_step_ == 1) {
        title(t.quality_title);
        lead(t.quality_lead);
        row(t.quality, t.quality_sub);
        const char* qualities[] = {t.original, t.balanced, t.high};
        int preset = quality_preset();
        if (segmented("##quality", qualities, 3, &preset)) apply_quality(preset);
        aspect_row(false);
        row(t.fps, t.fps_sub, true);
        const char* rates[] = {"30", "60", "120"};
        static const float kRates[] = {30, 60, 120};
        int rate = setting("frame_rate") >= 120 ? 2 : setting("frame_rate") >= 60 ? 1 : 0;
        if (segmented("##fps", rates, 3, &rate)) set_setting("frame_rate", kRates[rate]);
        if (big_button(t.next, "##next", false)) {
            wizard_ = false;  // the menu next, with every page, not straight into the game
            page_ = Page::kPlay;
            focus_panel_ = true;
            page_since_ = static_cast<float>(ImGui::GetTime());
        }
    }
}

// --- one frame ---

void Launcher::frame(float now, float dt) {
    const Texts& t = T();
    const ImVec2 screen(static_cast<float>(width_), static_cast<float>(height_));
    ImDrawList* back = ImGui::GetBackgroundDrawList();

    // Rain over the background.
    if (drops_.size() != 140) {
        drops_.clear();
        for (int i = 0; i < 140; ++i) {
            drops_.push_back(ImVec4(screen.x * std::rand() / RAND_MAX, screen.y * std::rand() / RAND_MAX,
                                    10 + 12.0f * std::rand() / RAND_MAX, 0));
        }
    }
    for (ImVec4& drop : drops_) {
        const float speed = px(drop.z) * 60;
        drop.y += speed * dt;
        drop.x -= speed * 0.25f * dt;
        if (drop.y > screen.y) {
            drop.y = -px(20);
            drop.x = screen.x * 1.2f * std::rand() / RAND_MAX;
        }
        back->AddLine(ImVec2(drop.x, drop.y), ImVec2(drop.x - px(drop.z) * 0.25f, drop.y + px(drop.z)), IM_COL32(220, 220, 225, 34));
    }

    // Webs: behind everything, and a small one for each click and page change.
    if (ImGui::IsMouseClicked(0)) web_.burst(ImGui::GetMousePos(), px(60), now);
    if (page_since_ != web_page_since_) {
        if (web_page_since_ >= 0) web_.burst(ImVec2(screen.x - px(644), px(220)), px(110), now);  // the column's edge
        web_page_since_ = page_since_;
    }
    // The spider hangs by the menu's selected item, past the end of its lit bar (side_menu's rows).
    const ImVec2 spider_at = wizard_ ? ImVec2(-1, -1) : ImVec2(px(540), px(240) + px(64) * static_cast<float>(menu_cursor_) + px(12));
    web_.draw(back, screen, scale_, now, dt, now - start_time_, ImGui::IsMousePosValid() ? ImGui::GetMousePos() : ImVec2(-1, -1),
              spider_at);

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(screen);
    ImGui::Begin("##launcher", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollWithMouse);
    list_ = ImGui::GetWindowDrawList();
    const float since = now - start_time_;

    header(since);

    // Menu (hidden during the first-run guide).
    if (!wizard_) {
        const char* labels[] = {t.play, t.settings, t.controls, t.about, t.quit};
        const Page targets[] = {Page::kPlay, Page::kSettings, Page::kControls, Page::kAbout, Page::kQuit};
        side_menu(now, since, labels, targets, 5);
    }
    panel(now, since);
    bottom_bar(since);
    g_alpha = 1;
    ImGui::End();
    after_frame(now, since);
}

// The logo, or the name if Windows cannot read the picture, and the port's tag under it.
void Launcher::header(float since) {
    g_alpha = ease_out(since / 1.0f);
    const ImVec2 logo_at(px(86), px(54) - px(30) * (1 - g_alpha));
    if (logo_) {
        list_->AddImage(ImTextureRef(reinterpret_cast<ImTextureID>(logo_.Get())), logo_at, ImVec2(logo_at.x + px(500), logo_at.y + px(84.5f)),
                        ImVec2(0, 0), ImVec2(1, 1), fade(IM_COL32_WHITE));
    } else {
        text(black_, px(64), logo_at, kInk, "SPIDER-MAN");
        text(black_, px(64), ImVec2(logo_at.x + measure(black_, px(64), "SPIDER-MAN ").x, logo_at.y), kRed, "2");
        text(heading_, px(26), ImVec2(logo_at.x + px(4), logo_at.y + px(66)), kRed, "PC PORT");
    }
    std::string tag;
    for (const char* c = "SM2PORT \xC2\xB7 PC"; *c; ++c) tag += *c;
    g_alpha = ease_out((since - 0.2f) / 0.8f);
    float tag_x = px(92);
    for (size_t i = 0; i < tag.size(); ++i) {  // letter-spaced
        const size_t length = (static_cast<unsigned char>(tag[i]) >= 0xC0) ? 2 : 1;
        const std::string letter = tag.substr(i, length);
        text(italic_, px(16), ImVec2(tag_x, px(186)), kRed, letter.c_str());
        tag_x += measure(italic_, px(16), letter.c_str()).x + px(6);
        i += length - 1;
    }
}

// The current page in the panel on the right, sliding in.
void Launcher::panel(float now, float since) {
    const float enter = ease_out((now - page_since_) / 0.45f);
    g_alpha = enter * ease_out((since - 0.3f) / 0.6f);
    page_alpha_ = g_alpha;
    panel_width_ = px(560);
    const float column_width = panel_width_ + px(84);
    const float panel_x = static_cast<float>(width_) - column_width + px(50) * (1 - enter);
    const float bar_y = static_cast<float>(height_) - px(56), top = px(72);
    view_top_ = px(3);
    view_bottom_ = bar_y;
    // Another page, tab or guide step starts at its top.
    const int tab = wizard_ ? 10 + wizard_step_ : page_ == Page::kSettings ? settings_tab_ : page_ == Page::kControls ? controls_tab_ : 0;
    if (page_ != scroll_page_ || tab != scroll_tab_) {
        scroll_page_ = page_;
        scroll_tab_ = tab;
        scroll_ = scroll_target_ = 0;
    }
    origin_ = ImVec2(panel_x + px(40), top - scroll_);
    cursor_ = 0;
    item_count_ = 0;
    item_shift_ = 0;
    list_->ChannelsSplit(2);
    row_marked_ = false;
    list_->ChannelsSetCurrent(1);
    // Rows scrolled out of the column are neither drawn nor hovered.
    ImGui::PushClipRect(ImVec2(panel_x, view_top_), ImVec2(panel_x + column_width, view_bottom_), true);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, g_alpha);
    if (!update_prompt_shown_ && !wizard_ && !in_game_ && update_available()) {
        update_prompt_ = update_prompt_shown_ = true;
        update_prompt_page_ = page_;
        page_since_ = now;
        focus_panel_ = true;  // Update already selected: one press of A
    }
    if (update_prompt_ && page_ != update_prompt_page_) update_prompt_ = false;
    if (update_prompt_ && !wizard_) {
        page_update();
    } else if (wizard_) {
        page_wizard();
    } else {
        switch (page_) {
            case Page::kPlay: in_game_ ? page_paused() : page_play(); break;
            case Page::kSettings: page_settings(); break;
            case Page::kControls: page_controls(); break;
            case Page::kAbout: page_about(); break;
            case Page::kLauncher: page_launcher(); break;
            case Page::kQuit: page_exit(); break;
        }
    }
    ImGui::PopStyleVar();
    origin_.y -= item_shift_;
    item_shift_ = 0;
    g_alpha = page_alpha_;

    // Scrolling: the wheel over the column, and a newly selected widget brought into sight.
    const float overflow = std::max(0.0f, top + cursor_ + px(24) - view_bottom_);
    const ImVec2 mouse = ImGui::GetIO().MousePos;
    if (mouse.x >= panel_x && mouse.y < view_bottom_ && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId)) {
        scroll_target_ -= ImGui::GetIO().MouseWheel * px(90);
    }
    const ImGuiContext& g = *ImGui::GetCurrentContext();
    if (g.NavWindow && g.NavId && g.NavId != scrolled_to_ && g.NavCursorVisible && !menu_has_focus_) {
        scrolled_to_ = g.NavId;
        const ImRect item = ImGui::WindowRectRelToAbs(g.NavWindow, g.NavWindow->NavRectRel[ImGuiNavLayer_Main]);
        if (item.Max.y > view_bottom_ - px(24)) scroll_target_ = scroll_ + item.Max.y + px(10) - (view_bottom_ - px(24));
        if (item.Min.y < top) {
            scroll_target_ = scroll_ - (top - item.Min.y + px(10));
            if (scroll_target_ < top) scroll_target_ = 0;  // near the top: the whole top, title included
        }
    }
    scroll_target_ = std::clamp(scroll_target_, 0.0f, overflow);
    scroll_ += (scroll_target_ - scroll_) * std::min(1.0f, ImGui::GetIO().DeltaTime * 14);
    if (std::fabs(scroll_target_ - scroll_) < 0.5f) scroll_ = scroll_target_;
    // More above or below: the column's colour over the edge, and a thin bar for where the page is.
    if (overflow > 0) {
        const ImU32 shade = fade(IM_COL32(12, 12, 14, 240)), clear = fade(IM_COL32(12, 12, 14, 0));
        const float edge = px(48), right = panel_x + column_width;
        if (scroll_ > 1) list_->AddRectFilledMultiColor(ImVec2(panel_x, view_top_), ImVec2(right, view_top_ + edge), shade, shade, clear, clear);
        if (scroll_ < overflow - 1) list_->AddRectFilledMultiColor(ImVec2(panel_x, view_bottom_ - edge), ImVec2(right, view_bottom_), clear, clear, shade, shade);
        const float track_a = top, track_b = view_bottom_ - px(16), track = track_b - track_a;
        const float thumb = track * (view_bottom_ - top) / (view_bottom_ - top + overflow);
        const float thumb_y = track_a + (track - thumb) * (scroll_ / overflow);
        list_->AddRectFilled(ImVec2(right - px(14), track_a), ImVec2(right - px(11), track_b), fade(IM_COL32(255, 255, 255, 20)));
        list_->AddRectFilled(ImVec2(right - px(14), thumb_y), ImVec2(right - px(11), thumb_y + thumb), fade(kRed));
    }
    ImGui::PopClipRect();

    list_->ChannelsSetCurrent(0);  // under the page's widgets
    const ImVec2 pa(panel_x, 0), pb(panel_x + column_width, bar_y);
    list_->AddRectFilled(pa, pb, fade(IM_COL32(12, 12, 14, 214)));
    list_->AddLine(pa, ImVec2(pa.x, pb.y), fade(IM_COL32(255, 255, 255, 20)), px(1));
    list_->AddRectFilled(pa, ImVec2(pb.x, pa.y + px(3)), fade(kRed));
    if (row_marked_) {
        list_->PushClipRect(ImVec2(panel_x, view_top_), ImVec2(pb.x, view_bottom_), true);
        list_->AddRectFilled(row_a_, row_b_, fade(IM_COL32(255, 255, 255, 28)));
        skewed_rect(list_, row_a_, ImVec2(row_a_.x + px(7), row_b_.y), fade(IM_COL32_WHITE), fade(IM_COL32_WHITE));
        list_->PopClipRect();
    }
    list_->ChannelsMerge();
}

// One more title, row or button of the page: it fades in and rises a little, 50 ms after the one above.
void Launcher::enter_item() {
    const float delay = 0.05f * static_cast<float>(std::min(item_count_++, 10));
    const float t = ease_out((static_cast<float>(ImGui::GetTime()) - page_since_ - 0.1f - delay) / 0.35f);
    origin_.y -= item_shift_;
    item_shift_ = px(14) * (1 - t);
    origin_.y += item_shift_;
    g_alpha = page_alpha_ * t;
}

// Keys acting on the whole launcher, after the frame's widgets.
void Launcher::after_frame(float now, float since) {
    // SM2_LAUNCHER_AUTOPLAY=<seconds>: test scripts press Play.
    static const float autoplay = [] {
        char value[16] = {};
        return GetEnvironmentVariableA("SM2_LAUNCHER_AUTOPLAY", value, sizeof(value)) ? static_cast<float>(std::atof(value)) : -1.0f;
    }();
    if (autoplay >= 0 && since >= autoplay && disc_) play_ = done_ = true;
    // Start on a controller plays from any page.
    if (!wizard_ && disc_ && rebinding_ < 0 && ImGui::IsKeyPressed(ImGuiKey_GamepadStart)) play_ = done_ = true;

    // Back: from the page to the menu, then to the first page; a step back in the guide.
    if (rebinding_ < 0 && cancel_frame_ != ImGui::GetFrameCount() &&
        (ImGui::IsKeyPressed(ImGuiKey_Escape) || ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight))) {
        if (wizard_) {
            if (wizard_step_ > 0) {
                --wizard_step_;
                page_since_ = now;
            }
        } else if (!menu_has_focus_) {
            back_to_menu();
        } else if (page_ != Page::kPlay) {
            page_ = Page::kPlay;
            menu_cursor_ = 0;
            page_since_ = now;
        }
    }
    leave_page_on_left();
}

// The page's widgets go back to ImGui's own navigation off, the menu on the left takes the keys again.
void Launcher::back_to_menu() {
    menu_has_focus_ = true;
    focus_panel_ = false;
    ImGui::SetNavID(0, ImGuiNavLayer_Main, 0, ImRect());
}

// Left on the page's leftmost widget (ImGui found nothing further left): back to the menu.
void Launcher::leave_page_on_left() {
    const ImGuiID nav_id = ImGui::GetCurrentContext()->NavId;
    if (left_pending_ && nav_id == left_from_) back_to_menu();
    left_pending_ = false;
    if (!menu_has_focus_ && !wizard_ && rebinding_ < 0 && !ImGui::IsAnyItemActive() &&
        !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId) &&
        key_pressed({ImGuiKey_LeftArrow, ImGuiKey_GamepadDpadLeft})) {
        left_pending_ = true;
        left_from_ = nav_id;
    }
}

// The menu on the left: one item per page, the current one on a leaning red bar. Moving the mouse over an item opens
// its page; Resume (game) acts when pressed. Keyboard and controller: up and down move through the
// items (and their pages), right enters the page, Enter or A acts or enters.
void Launcher::side_menu(float now, float since, const char* const* labels, const Page* targets, int count) {
    const auto select = [&](int i) {
        menu_cursor_ = i;
        if (page_ != targets[i]) {
            page_ = targets[i];
            page_since_ = now;
        }
    };
    const auto act = [&](int i) {
        if (in_game_ && targets[i] == Page::kPlay) {
            resume();
        } else if (!in_game_ && targets[i] == Page::kPlay && disc_) {
            play_ = done_ = true;
        } else {
            menu_has_focus_ = false;  // into the page
            focus_panel_ = true;
        }
    };
    if (menu_cursor_ >= count || targets[menu_cursor_] != page_) {
        for (int i = 0; i < count; ++i) {
            if (targets[i] == page_) menu_cursor_ = i;
        }
    }
    if (menu_has_focus_ && rebinding_ < 0) {
        if (menu_key_pressed({ImGuiKey_UpArrow, ImGuiKey_GamepadDpadUp})) {
            select((menu_cursor_ + count - 1) % count);
        } else if (menu_key_pressed({ImGuiKey_DownArrow, ImGuiKey_GamepadDpadDown})) {
            select((menu_cursor_ + 1) % count);
        } else if (key_pressed({ImGuiKey_Enter, ImGuiKey_KeypadEnter, ImGuiKey_GamepadFaceDown})) {
            act(menu_cursor_);
        } else if (key_pressed({ImGuiKey_RightArrow, ImGuiKey_GamepadDpadRight})) {
            menu_has_focus_ = false;
            focus_panel_ = true;
        }
    }
    // LB and RB (L1 and R1), Q and E: the previous and next page, from anywhere; on Settings they change its tab.
    if (rebinding_ < 0 && page_ != Page::kSettings && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId)) {
        const bool previous = key_pressed({ImGuiKey_GamepadL1, ImGuiKey_Q, ImGuiKey_PageUp});
        const bool next = key_pressed({ImGuiKey_GamepadR1, ImGuiKey_E, ImGuiKey_PageDown});
        if (previous || next) {
            if (!menu_has_focus_) back_to_menu();
            select((menu_cursor_ + (next ? 1 : count - 1)) % count);
        }
    }
    for (int i = 0; i < count; ++i) {
        g_alpha = ease_out((since - 0.25f - 0.07f * static_cast<float>(i)) / 0.7f);
        const float enter = (1 - g_alpha) * -px(60);
        const ImVec2 a(px(86) + enter, px(240) + px(64) * static_cast<float>(i));
        ImGui::SetCursorScreenPos(a);
        ImGui::PushID(i);
        const bool pressed = ImGui::InvisibleButton("##menu", ImVec2(px(360), px(54)));  // the keys are handled above
        const bool hovered = ImGui::IsItemHovered();
        ImGui::PopID();
        const ImVec2 mouse = ImGui::GetIO().MouseDelta;
        if (hovered && mouse.x * mouse.x + mouse.y * mouse.y > 0 && hover_item_ != i) {  // the mouse arrived here
            hover_item_ = i;
            hover_since_ = now;
            hover_armed_ = true;
        }
        if (hovered && hover_armed_ && hover_item_ == i && now - hover_since_ > 0.12f) {  // and rested a moment
            hover_armed_ = false;
            select(i);
        }
        if (!hovered && hover_item_ == i) hover_item_ = -1;
        if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        if (pressed) {
            select(i);
            act(i);
        }
        const float on = anim(ImGui::GetID(labels[i]), targets[i] == page_);
        const float shift = px(16) * on;
        const float bar = measure(black_, px(36), labels[i]).x + px(64);  // the label plus padding
        const ImVec2 b(a.x + bar * on + shift, a.y + px(54));
        if (on > 0.01f) {
            // Brighter while the keys move through the menu; darker once they work on the page.
            const float lit = anim(ImGui::GetID(labels[i]) + 1, menu_has_focus_ || wizard_);
            skewed_rect(list_, ImVec2(a.x + shift, a.y), b, mix(kRedDark, kRed, 0.5f + 0.5f * lit), kRedDark);
            skewed_rect(list_, ImVec2(a.x - px(14) + shift, a.y), ImVec2(a.x - px(8) + shift, b.y),
                        fade(kChrome, on * (0.4f + 0.6f * lit)), fade(kChrome, on * (0.4f + 0.6f * lit)));
            // The bar trails off to the right, and a glint runs along it every 2.4 s.
            skewed_rect(list_, ImVec2(b.x, a.y), ImVec2(b.x + px(150) * on, b.y), fade(kRedDark, 0.6f * on), fade(kRedDark, 0));
            const float run = ease_out(std::fmod(now / 2.4f, 1.0f) / 0.6f), glint = px(70);
            const float x = a.x + shift - glint + (b.x + px(150) - a.x - shift + glint) * run;
            const ImU32 clear = fade(IM_COL32_WHITE, 0), light = fade(IM_COL32_WHITE, 0.4f * on * (1 - run));
            list_->PushClipRect(ImVec2(a.x + shift, a.y), ImVec2(b.x + px(150) * on, b.y), true);
            list_->AddRectFilledMultiColor(ImVec2(x - glint, a.y), ImVec2(x, b.y), clear, light, light, clear);
            list_->AddRectFilledMultiColor(ImVec2(x, a.y), ImVec2(x + glint, b.y), light, clear, clear, light);
            list_->PopClipRect();
        }
        text(black_, px(36), ImVec2(a.x + px(22) + shift, a.y + px(7)), mix(hovered ? kInk : kDim, IM_COL32_WHITE, on), labels[i]);
        if (targets[i] == Page::kAbout && update_available()) {  // a newer version: a dot after the label
            const ImVec2 dot(a.x + px(22) + shift + measure(black_, px(36), labels[i]).x + px(16), a.y + px(16));
            const float p = std::fmod(static_cast<float>(ImGui::GetTime()), 1.8f) / 1.8f;
            list_->AddCircleFilled(dot, px(6), fade(kAmber));
            list_->AddCircle(dot, px(6) + px(10) * p, fade(kAmber, 0.6f * (1 - p)), 0, px(2));
        }
    }
}

// Disc, controller and version on the left; the keys that select and go back on the right.
void Launcher::bottom_bar(float since) {
    const Texts& t = T();
    const ImVec2 screen(static_cast<float>(width_), static_cast<float>(height_));
    g_alpha = ease_out((since - 0.4f) / 0.6f);
    const float bar_y = screen.y - px(56);
    list_->AddRectFilled(ImVec2(0, bar_y), screen, fade(IM_COL32(4, 4, 5, 196)));
    list_->AddLine(ImVec2(0, bar_y), ImVec2(screen.x, bar_y), fade(IM_COL32(255, 255, 255, 18)));
    float x = px(86);
    const float text_y = bar_y + px(17);
    const auto field = [&](const char* label, const char* value) {
        text(body_, px(18), ImVec2(x, text_y), kDim, label);
        x += measure(body_, px(18), label).x + px(6);
        text(body_bold_, px(18), ImVec2(x, text_y), kInk, value);
        x += measure(body_bold_, px(18), value).x + px(28);
    };
    if (!in_game_) {  // first in the bar: the launcher's music on and off; the game's own volume stays in the settings
        const bool muted = setting("launcher_mute") != 0;
        const ImVec2 at(x - px(10), bar_y + px(12)), end(at.x + px(40), bar_y + px(44));
        const bool hover = ImGui::IsMouseHoveringRect(at, end);
        if (hover) {
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            list_->AddRectFilled(at, end, fade(IM_COL32(255, 255, 255, 28)), px(16));
        }
        const ImU32 ink = fade(hover ? kInk : kDim);
        const float cx = at.x + px(10), cy = at.y + px(16), s = px(14);
        list_->AddRectFilled(ImVec2(cx, cy - s * 0.2f), ImVec2(cx + s * 0.3f, cy + s * 0.2f), ink);
        const ImVec2 cone[] = {ImVec2(cx + s * 0.3f, cy - s * 0.2f), ImVec2(cx + s * 0.7f, cy - s * 0.5f),
                               ImVec2(cx + s * 0.7f, cy + s * 0.5f), ImVec2(cx + s * 0.3f, cy + s * 0.2f)};
        list_->AddConvexPolyFilled(cone, 4, ink);
        if (muted) {
            list_->AddLine(ImVec2(cx + s * 0.95f, cy - s * 0.25f), ImVec2(cx + s * 1.45f, cy + s * 0.25f), ink, px(1.8f));
            list_->AddLine(ImVec2(cx + s * 0.95f, cy + s * 0.25f), ImVec2(cx + s * 1.45f, cy - s * 0.25f), ink, px(1.8f));
        } else {
            for (const float r : {0.45f, 0.8f}) {
                list_->PathArcTo(ImVec2(cx + s * 0.7f, cy), s * r, -0.9f, 0.9f);
                list_->PathStroke(ink, 0, px(1.6f));
            }
        }
        if (hover && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) set_setting("launcher_mute", muted ? 0.0f : 1.0f);
        x = end.x + px(20);
    }
    if (!in_game_) field(t.bar_disc, disc_ ? t.bar_disc_ok : t.bar_disc_none);
    field(t.bar_pad, pad_connected_ ? t.bar_pad_on : t.bar_pad_off);
    field(t.bar_version, SM2PORT_VERSION);
    // In sight on every page, in the in-game menu too: a newer version (to About, which installs it) and the report.
    // Over the bar, bottom left, apart from its fields: rounded buttons to the update, the report, the support, the music.
    float button_x = px(86);
    const float button_y = bar_y - px(52);
    struct BarButton {
        ImVec2 at;
        bool hover, clicked;
    };
    // Pills with a soft shadow that rise a little under the mouse: glass (`fill` 0) or solid in `fill`.
    const auto button = [&](float width, ImU32 fill) {
        BarButton b{ImVec2(button_x, button_y), false, false};
        b.hover = ImGui::IsMouseHoveringRect(b.at, ImVec2(button_x + width, button_y + px(36)));
        if (b.hover) {
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            b.at.y -= px(2);
        }
        const ImVec2 end(b.at.x + width, b.at.y + px(36));
        list_->AddRectFilled(ImVec2(b.at.x, b.at.y + px(4)), ImVec2(end.x, end.y + px(4)), fade(IM_COL32(0, 0, 0, b.hover ? 120 : 80)), px(18));
        if (fill) {
            list_->AddRectFilled(b.at, end, fade(b.hover ? mix(fill, IM_COL32(255, 255, 255, 255), 0.15f) : fill), px(18));
            list_->AddRectFilled(ImVec2(b.at.x + px(10), b.at.y + px(1)), ImVec2(end.x - px(10), b.at.y + px(2)), fade(IM_COL32(255, 255, 255, 70)));
        } else {
            list_->AddRectFilled(b.at, end, fade(IM_COL32(18, 18, 22, 190)), px(18));
            list_->AddRectFilled(b.at, end, fade(IM_COL32(255, 255, 255, b.hover ? 40 : 20)), px(18));
            list_->AddRect(b.at, end, fade(IM_COL32(255, 255, 255, b.hover ? 70 : 36)), px(18), 0, px(1));
        }
        b.clicked = b.hover && ImGui::IsMouseClicked(ImGuiMouseButton_Left);
        button_x = end.x + px(10);
        return b;
    };
    enum { kNoIcon, kFlag, kMug };
    const auto link = [&](const char* label, ImU32 colour, int icon = kNoIcon, ImU32 fill = 0, bool pulse = false) {
        const ImVec2 size = measure(body_bold_, px(16), label);
        const float icon_width = icon == kNoIcon ? 0 : px(26);
        const BarButton b = button(size.x + px(36) + icon_width, fill);
        if (pulse) {  // a crash to report: an amber border and a ring that widens and fades, every 1.6 s
            const float width = size.x + px(36) + icon_width, p = std::fmod(static_cast<float>(ImGui::GetTime()), 1.6f) / 1.6f;
            const ImVec2 end(b.at.x + width, b.at.y + px(36));
            list_->AddRect(b.at, end, fade(colour), px(18), 0, px(1.5f));
            const float grow = px(10) * p;
            const ImU32 ring = (colour & 0x00FFFFFFu) | (static_cast<ImU32>(200 * (1 - p)) << 24);
            list_->AddRect(ImVec2(b.at.x - grow, b.at.y - grow), ImVec2(end.x + grow, end.y + grow), fade(ring), px(18) + grow, 0, px(2));
        }
        const ImU32 ink = fade(colour);
        const float s = px(16), ix = b.at.x + px(16), cy = b.at.y + px(18);
        if (icon == kFlag) {  // a flag on its pole
            list_->AddLine(ImVec2(ix + s * 0.12f, cy - s * 0.55f), ImVec2(ix + s * 0.12f, cy + s * 0.55f), ink, px(1.8f));
            const ImVec2 flag[] = {ImVec2(ix + s * 0.12f, cy - s * 0.55f), ImVec2(ix + s * 0.95f, cy - s * 0.45f),
                                   ImVec2(ix + s * 0.95f, cy + s * 0.05f), ImVec2(ix + s * 0.12f, cy - s * 0.05f)};
            list_->AddConvexPolyFilled(flag, 4, ink);
        } else if (icon == kMug) {  // Ko-fi's cup with its heart
            list_->AddRect(ImVec2(ix, cy - s * 0.42f), ImVec2(ix + s * 0.78f, cy + s * 0.45f), ink, s * 0.14f, 0, px(1.7f));
            list_->PathArcTo(ImVec2(ix + s * 0.8f, cy - s * 0.02f), s * 0.24f, -1.5708f, 1.5708f);
            list_->PathStroke(ink, 0, px(1.7f));
            const ImU32 heart = ink;
            const float hx = ix + s * 0.39f, hy = cy - s * 0.02f, r = s * 0.1f;
            list_->AddCircleFilled(ImVec2(hx - r * 0.95f, hy - r * 0.35f), r, heart);
            list_->AddCircleFilled(ImVec2(hx + r * 0.95f, hy - r * 0.35f), r, heart);
            list_->AddTriangleFilled(ImVec2(hx - r * 1.9f, hy - r * 0.05f), ImVec2(hx + r * 1.9f, hy - r * 0.05f),
                                     ImVec2(hx, hy + r * 1.9f), heart);
        }
        text(body_bold_, px(16), ImVec2(b.at.x + px(18) + icon_width, b.at.y + (px(36) - size.y) / 2), ink, label);
        return b.clicked;
    };
    if (update_available()) {
        std::string version;
        {
            std::lock_guard<std::mutex> lock(updates_.mutex);
            version = updates_.version;
        }
        char label[64];
        std::snprintf(label, sizeof(label), t.update_to, version.c_str());
        if (link(label, kAmber)) {
            page_ = Page::kAbout;
            page_since_ = static_cast<float>(ImGui::GetTime());
        }
    }
    if (crash_report_ready() ? link(t.crash_link, kAmber, kFlag, 0, true) : link(t.report, kInk, kFlag)) report_problem();
    if (link(t.support, IM_COL32(255, 255, 255, 255), kMug, IM_COL32(255, 94, 91, 255))) {  // Ko-fi's colour
        ShellExecuteA(nullptr, "open", "https://ko-fi.com/sicksartori", nullptr, nullptr, SW_SHOWNORMAL);
    }
    float right = screen.x - px(86);
    const bool pad = pad_connected_;
    const auto hint = [&](const char* key, ImU32 colour, const char* label) {
        const float label_width = measure(body_, px(18), label).x;
        right -= label_width;
        text(body_, px(18), ImVec2(right, text_y), kDim, label);
        if (pad) {  // the button's glyph
            const float key_width = pad_icon(list_, key, ImVec2(0, 0), px(22), false);
            right -= key_width + px(8);
            pad_icon(list_, key, ImVec2(right, text_y), px(22));
        } else {  // keycaps, one per key: "Q E" is two, the four arrows four
            const std::string keys = key;
            const bool arrows = keys.rfind("\xE2\x86", 0) == 0;
            std::vector<std::string> caps;
            for (size_t i = 0; i < keys.size();) {
                const size_t end = arrows ? i + 3 : std::min(keys.find(' ', i), keys.size());
                caps.push_back(keys.substr(i, end - i));
                i = arrows ? end : end + 1;
            }
            const float cap_h = px(24), gap = px(4), depth = px(3);
            float total = -gap;
            for (const std::string& cap : caps) total += std::max(cap_h, measure(body_bold_, px(14), cap.c_str()).x + px(12)) + gap;
            right -= total + px(8);
            float cap_x = right;
            const float top = text_y - px(2);
            for (const std::string& cap : caps) {
                const float w = std::max(cap_h, measure(body_bold_, px(14), cap.c_str()).x + px(12));
                list_->AddRectFilled(ImVec2(cap_x, top + depth), ImVec2(cap_x + w, top + cap_h), fade(mix(colour, IM_COL32(0, 0, 0, 255), 0.5f)), px(5));
                list_->AddRectFilled(ImVec2(cap_x, top), ImVec2(cap_x + w, top + cap_h - depth), fade(colour), px(5));
                const ImVec2 size = measure(body_bold_, px(14), cap.c_str());
                text(body_bold_, px(14), ImVec2(cap_x + (w - size.x) / 2, top + (cap_h - depth - size.y) / 2), IM_COL32(6, 6, 7, 255), cap.c_str());
                cap_x += w + gap;
            }
        }
        right -= px(24);
    };
    // Every key of this screen, read left to right: move, select, back, tabs or pages, play or resume (drawn from the
    // right). The controller's buttons when one is connected, else the keyboard's.
    if (in_game_) {
        hint(pad ? "Start" : "F1", kChrome, t.resume_hint);
    } else if (!wizard_ && disc_ && pad) {  // on the keyboard Enter is already there, to select
        hint("Start", kChrome, t.play_hint);
    }
    if (!wizard_) hint(pad ? "LB RB" : "Q E", kChrome, page_ == Page::kSettings ? t.tabs_hint : t.pages_hint);
    hint(pad ? "B" : "Esc", IM_COL32(255, 90, 90, 255), t.back);
    hint(pad ? "A" : (in_language("Enter", "Invio", "Enter", "Intro")), kGreen, t.select);
    hint(pad ? t.dpad : "\xE2\x86\x91\xE2\x86\x93\xE2\x86\x90\xE2\x86\x92", kChrome,
         pad && menu_has_focus_ && !wizard_ ? t.enter_hint : t.move_hint);
}

// --- in game ---

// Whether the keys and buttons that close the menu are let go: otherwise the resumed game would see them (Start
// would open its own pause menu, Enter or A would choose something).
bool closing_inputs_released(decltype(&XInputGetState) get_state) {
    for (const int key : {VK_ESCAPE, VK_RETURN, VK_SPACE, VK_F1, VK_BACK, VK_LBUTTON}) {
        if (key_down(key)) return false;
    }
    XINPUT_STATE state;
    for (DWORD i = 0; get_state && i < 4; ++i) {
        if (get_state(i, &state) == ERROR_SUCCESS &&
            (state.Gamepad.wButtons || state.Gamepad.bLeftTrigger > 30 || state.Gamepad.bRightTrigger > 30)) {
            return false;
        }
    }
    return true;
}

// The controllers into ImGui, like its Win32 backend but for every port (the backend reads only the first, and only
// learns of a controller plugged in later from a window message the game window does not pass on): their buttons
// together. The left stick also works as a d-pad, so it moves through menus and pages, with hysteresis so a
// direction holds until the stick comes well back.
void Launcher::poll_gamepads(float now) {
    ImGuiIO& io = ImGui::GetIO();
    const bool rescan = now - pad_rescan_ > 0.5f;  // XInputGetState on an empty port is slow
    if (rescan) pad_rescan_ = now;
    XINPUT_GAMEPAD pad{};
    bool any = false;
    for (DWORD i = 0; xinput_get_state_ && i < 4; ++i) {
        if (!pad_present_[i] && !rescan) continue;
        XINPUT_STATE state{};
        pad_present_[i] = xinput_get_state_(i, &state) == ERROR_SUCCESS;
        if (!pad_present_[i]) continue;
        any = true;
        const XINPUT_GAMEPAD& g = state.Gamepad;
        pad.wButtons |= g.wButtons;
        pad.bLeftTrigger = std::max(pad.bLeftTrigger, g.bLeftTrigger);
        pad.bRightTrigger = std::max(pad.bRightTrigger, g.bRightTrigger);
        const auto larger = [](SHORT a, SHORT b) { return std::abs(static_cast<int>(a)) >= std::abs(static_cast<int>(b)) ? a : b; };
        pad.sThumbLX = larger(pad.sThumbLX, g.sThumbLX);
        pad.sThumbLY = larger(pad.sThumbLY, g.sThumbLY);
        pad.sThumbRX = larger(pad.sThumbRX, g.sThumbRX);
        pad.sThumbRY = larger(pad.sThumbRY, g.sThumbRY);
    }
    pad_connected_ = any;
    // The Controls page waiting for a button: a button that goes down is the answer, and the menus see nothing.
    static constexpr WORD kBits[kPadButtons] = {
        XINPUT_GAMEPAD_A, XINPUT_GAMEPAD_B, XINPUT_GAMEPAD_X, XINPUT_GAMEPAD_Y, XINPUT_GAMEPAD_LEFT_SHOULDER,
        XINPUT_GAMEPAD_RIGHT_SHOULDER, 0, 0, XINPUT_GAMEPAD_LEFT_THUMB, XINPUT_GAMEPAD_RIGHT_THUMB, XINPUT_GAMEPAD_START,
        XINPUT_GAMEPAD_BACK, XINPUT_GAMEPAD_DPAD_UP, XINPUT_GAMEPAD_DPAD_DOWN, XINPUT_GAMEPAD_DPAD_LEFT,
        XINPUT_GAMEPAD_DPAD_RIGHT};
    uint32_t down = 0;
    for (int i = 0; i < kPadButtons; ++i) {
        const bool on = static_cast<PadButton>(i) == PadButton::kLeftTrigger    ? pad.bLeftTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD
                        : static_cast<PadButton>(i) == PadButton::kRightTrigger ? pad.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD
                                                                                : (pad.wButtons & kBits[i]) != 0;
        if (on) down |= 1u << i;
    }
    const uint32_t pressed = down & ~pad_buttons_before_;
    pad_buttons_before_ = down;
    if (pad_rebinding_ >= 0) {
        for (int i = 0; i < kPadButtons && pad_captured_ < 0; ++i) {
            if (pressed & (1u << i)) pad_captured_ = i;
        }
        pad = {};
    }
    if (!any) {
        io.BackendFlags &= ~ImGuiBackendFlags_HasGamepad;  // ImGui then clears the gamepad keys
        stick_x_ = stick_y_ = 0;
        return;
    }
    // The Back and Start that opened the menu are still down for a while: the menu must not see them as new presses.
    constexpr WORD kOpening = XINPUT_GAMEPAD_START | XINPUT_GAMEPAD_BACK;
    if (opening_buttons_held_) {
        if (pad.wButtons & kOpening) pad.wButtons &= ~kOpening;
        else opening_buttons_held_ = false;
    }
    io.BackendFlags |= ImGuiBackendFlags_HasGamepad;
    const auto axis = [](SHORT value, int& direction) {
        const float v = static_cast<float>(value) / 32767.0f;
        if (direction == 0 && v > 0.55f) direction = 1;
        else if (direction == 0 && v < -0.55f) direction = -1;
        else if (direction != 0 && std::fabs(v) < 0.35f) direction = 0;
    };
    const int was_x = stick_x_, was_y = stick_y_;
    axis(pad.sThumbLX, stick_x_);
    axis(pad.sThumbLY, stick_y_);
    // The stick presses the d-pad in pulses at a menu's pace: once when it tilts, then after kStickDelay every
    // kStickRate while it stays tilted. Held down for real, ImGui would repeat 20 times a second.
    constexpr float kStickDelay = 0.4f, kStickRate = 0.15f;
    bool pulse = false;
    if (stick_x_ != was_x || stick_y_ != was_y) {
        pulse = stick_x_ != 0 || stick_y_ != 0;
        stick_repeat_at_ = now + kStickDelay;
    } else if ((stick_x_ != 0 || stick_y_ != 0) && now >= stick_repeat_at_) {
        pulse = true;
        stick_repeat_at_ = now + kStickRate;
    }
    const auto button = [&](ImGuiKey key, WORD mask, bool also = false) { io.AddKeyEvent(key, (pad.wButtons & mask) != 0 || also); };
    const auto analog = [&](ImGuiKey key, int value, int v0, int v1) {
        const float v = std::clamp(static_cast<float>(value - v0) / static_cast<float>(v1 - v0), 0.0f, 1.0f);
        io.AddKeyAnalogEvent(key, v > 0.10f, v);
    };
    button(ImGuiKey_GamepadStart, XINPUT_GAMEPAD_START);
    button(ImGuiKey_GamepadBack, XINPUT_GAMEPAD_BACK);
    button(ImGuiKey_GamepadFaceLeft, XINPUT_GAMEPAD_X);
    button(ImGuiKey_GamepadFaceRight, XINPUT_GAMEPAD_B);
    button(ImGuiKey_GamepadFaceUp, XINPUT_GAMEPAD_Y);
    button(ImGuiKey_GamepadFaceDown, XINPUT_GAMEPAD_A);
    button(ImGuiKey_GamepadDpadLeft, XINPUT_GAMEPAD_DPAD_LEFT, pulse && stick_x_ < 0);
    button(ImGuiKey_GamepadDpadRight, XINPUT_GAMEPAD_DPAD_RIGHT, pulse && stick_x_ > 0);
    button(ImGuiKey_GamepadDpadUp, XINPUT_GAMEPAD_DPAD_UP, pulse && stick_y_ > 0);
    button(ImGuiKey_GamepadDpadDown, XINPUT_GAMEPAD_DPAD_DOWN, pulse && stick_y_ < 0);
    button(ImGuiKey_GamepadL1, XINPUT_GAMEPAD_LEFT_SHOULDER);
    button(ImGuiKey_GamepadR1, XINPUT_GAMEPAD_RIGHT_SHOULDER);
    button(ImGuiKey_GamepadL3, XINPUT_GAMEPAD_LEFT_THUMB);
    button(ImGuiKey_GamepadR3, XINPUT_GAMEPAD_RIGHT_THUMB);
    analog(ImGuiKey_GamepadL2, pad.bLeftTrigger, XINPUT_GAMEPAD_TRIGGER_THRESHOLD, 255);
    analog(ImGuiKey_GamepadR2, pad.bRightTrigger, XINPUT_GAMEPAD_TRIGGER_THRESHOLD, 255);
    constexpr int kDead = XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE;
    analog(ImGuiKey_GamepadLStickLeft, pad.sThumbLX, -kDead, -32768);
    analog(ImGuiKey_GamepadLStickRight, pad.sThumbLX, kDead, 32767);
    analog(ImGuiKey_GamepadLStickUp, pad.sThumbLY, kDead, 32767);
    analog(ImGuiKey_GamepadLStickDown, pad.sThumbLY, -kDead, -32768);
    analog(ImGuiKey_GamepadRStickLeft, pad.sThumbRX, -kDead, -32768);
    analog(ImGuiKey_GamepadRStickRight, pad.sThumbRX, kDead, 32767);
    analog(ImGuiKey_GamepadRStickUp, pad.sThumbRY, kDead, 32767);
    analog(ImGuiKey_GamepadRStickDown, pad.sThumbRY, -kDead, -32768);
}

// A thin red frame around the last ImGui widget while it is hovered or focused, like the launcher's own buttons;
// ImGui's own navigation rectangle is off.
// Only while keys or a controller move through the page: ImGui keeps the focus while the menu on the left has them, and
// after a click, and two selections at once say neither.
bool Launcher::nav_selected() const {
    return ImGui::IsItemFocused() && (!menu_has_focus_ || wizard_) && ImGui::GetCurrentContext()->NavCursorVisible;
}

void Launcher::focus_frame(ImVec2 a, ImVec2 b) {
    if (!nav_selected()) return;
    row_marked_ = true;
    row_a_ = a;
    row_b_ = b;
}

void Launcher::focus_ring() {
    const float hot = anim(ImGui::GetItemID(), ImGui::IsItemHovered() || ImGui::IsItemFocused());
    if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    if (hot < 0.01f) return;
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    list_->AddRect(ImVec2(a.x - px(2), a.y - px(2)), ImVec2(b.x + px(2), b.y + px(2)), fade(kRed, hot), 0, 0, px(1.5f));
}

// Xbox-style glyphs for the controller's buttons, drawn with circles and rounded boxes (no textures): the face
// buttons in their colours, bumpers and triggers, the sticks with their direction, the d-pad, Start and Back. The
// names are the bindings' and the hints' ("A", "LB", "RT", "L ←", "D-pad ↑", "Start", "Back", "Black",
// "White", "LB RB"). Returns the width used; with `draw` false it only measures.
float Launcher::pad_icon(ImDrawList* list, const char* name, ImVec2 at, float h, bool draw) {
    const std::string n = name;
    const float cy = at.y + h / 2;
    const ImU32 ink = fade(IM_COL32(6, 6, 7, 255)), chrome = fade(kChrome);
    const auto label = [&](const char* str, float cx, float size, ImU32 colour) {
        if (!draw) return;
        const ImVec2 s = measure(body_bold_, size, str);
        list->AddText(body_bold_, size, ImVec2(cx - s.x / 2, cy - s.y / 2), colour, str);
    };
    const auto circle = [&](const char* letter, ImU32 colour) {
        if (draw) list->AddCircleFilled(ImVec2(at.x + h / 2, cy), h / 2, fade(colour));
        label(letter, at.x + h / 2, h * 0.62f, ink);
        return h;
    };
    const auto bumper = [&](const char* str, float x) {  // wide and low, rounder on top
        const float w = h * 1.7f, top = cy - h * 0.34f, bottom = cy + h * 0.34f;
        if (draw) {
            list->AddRectFilled(ImVec2(x, top), ImVec2(x + w, cy + h * 0.1f), chrome, h * 0.32f, ImDrawFlags_RoundCornersTop);
            list->AddRectFilled(ImVec2(x, cy - h * 0.05f), ImVec2(x + w, bottom), chrome, h * 0.1f, ImDrawFlags_RoundCornersBottom);
        }
        label(str, x + w / 2, h * 0.5f, ink);
        return w;
    };
    const auto trigger = [&](const char* str) {  // tall, rounder on top
        const float w = h * 1.05f;
        if (draw) {
            list->AddRectFilled(ImVec2(at.x, at.y), ImVec2(at.x + w, cy + h * 0.1f), chrome, h * 0.42f, ImDrawFlags_RoundCornersTop);
            list->AddRectFilled(ImVec2(at.x, cy - h * 0.1f), ImVec2(at.x + w, at.y + h), chrome, h * 0.14f, ImDrawFlags_RoundCornersBottom);
        }
        label(str, at.x + w / 2, h * 0.5f, ink);
        return w;
    };
    // The direction at the end of the name: an arrow in UTF-8.
    ImVec2 direction(0, 0);
    if (n.size() >= 3) {
        const std::string arrow = n.substr(n.size() - 3);
        if (arrow == "\xE2\x86\x91") direction = ImVec2(0, -1);
        else if (arrow == "\xE2\x86\x93") direction = ImVec2(0, 1);
        else if (arrow == "\xE2\x86\x90") direction = ImVec2(-1, 0);
        else if (arrow == "\xE2\x86\x92") direction = ImVec2(1, 0);
    }
    if (playstation_pad()) {  // the same buttons with PlayStation's symbols and names; the bindings keep Xbox's
        const auto face = [&](int shape, ImU32 colour) {  // the cross, circle, square and triangle on a chrome disc
            if (!draw) return h;
            const ImVec2 c(at.x + h / 2, cy);
            const float r = h * 0.22f, width = h * 0.085f;
            const ImU32 symbol = fade(colour);
            list->AddCircleFilled(c, h / 2, chrome);
            if (shape == 0) {
                list->AddLine(ImVec2(c.x - r, c.y - r), ImVec2(c.x + r, c.y + r), symbol, width);
                list->AddLine(ImVec2(c.x - r, c.y + r), ImVec2(c.x + r, c.y - r), symbol, width);
            } else if (shape == 1) {
                list->AddCircle(c, r * 1.05f, symbol, 0, width);
            } else if (shape == 2) {
                list->AddRect(ImVec2(c.x - r * 0.9f, c.y - r * 0.9f), ImVec2(c.x + r * 0.9f, c.y + r * 0.9f), symbol, 0, 0, width);
            } else {
                list->AddTriangle(ImVec2(c.x, c.y - r * 1.1f), ImVec2(c.x + r * 1.1f, c.y + r * 0.8f),
                                  ImVec2(c.x - r * 1.1f, c.y + r * 0.8f), symbol, width);
            }
            return h;
        };
        if (n == "A") return face(0, IM_COL32(45, 110, 220, 255));
        if (n == "B") return face(1, IM_COL32(220, 45, 60, 255));
        if (n == "X") return face(2, IM_COL32(200, 70, 170, 255));
        if (n == "Y") return face(3, IM_COL32(0, 160, 120, 255));
        if (n == "LB" || n == "White") return bumper("L1", at.x);
        if (n == "RB" || n == "Black") return bumper("R1", at.x);
        if (n == "LB RB") {
            const float w = bumper("L1", at.x);
            return w + h * 0.25f + bumper("R1", at.x + w + h * 0.25f);
        }
        if (n == "LT" || n == "RT") return trigger(playstation_name(n));
        if (n == "Back") name = playstation_name(n);  // drawn as a named pill below; Start's three lines are Options'
    }
    if (n == "A") return circle("A", kGreen);
    if (n == "B") return circle("B", IM_COL32(255, 90, 90, 255));
    if (n == "X") return circle("X", IM_COL32(90, 150, 255, 255));
    if (n == "Y") return circle("Y", IM_COL32(255, 210, 60, 255));
    if (n == "LB" || n == "White") return bumper("LB", at.x);
    if (n == "RB" || n == "Black") return bumper("RB", at.x);
    if (n == "LB RB") {
        const float w = bumper("LB", at.x);
        return w + h * 0.25f + bumper("RB", at.x + w + h * 0.25f);
    }
    if (n == "LT" || n == "RT") return trigger(name);
    if (n == "Start" || (n == "Back" && name == n)) {
        if (draw) {
            const ImVec2 c(at.x + h / 2, cy);
            list->AddCircleFilled(c, h / 2, chrome);
            if (n == "Start") {  // three lines
                for (int i = -1; i <= 1; ++i) {
                    list->AddLine(ImVec2(c.x - h * 0.24f, c.y + h * 0.19f * static_cast<float>(i)),
                                  ImVec2(c.x + h * 0.24f, c.y + h * 0.19f * static_cast<float>(i)), ink, h * 0.09f);
                }
            } else {  // two overlapping squares
                list->AddRect(ImVec2(c.x - h * 0.26f, c.y - h * 0.08f), ImVec2(c.x + h * 0.06f, c.y + h * 0.26f), ink, 0, 0, h * 0.08f);
                list->AddRect(ImVec2(c.x - h * 0.06f, c.y - h * 0.26f), ImVec2(c.x + h * 0.26f, c.y + h * 0.08f), ink, 0, 0, h * 0.08f);
            }
        }
        return h;
    }
    if (n.rfind("D-pad", 0) == 0 || n.rfind("Croce", 0) == 0) {  // a cross, the pressed arm in red
        if (draw) {
            const ImVec2 c(at.x + h / 2, cy);
            const float arm = h * 0.17f, reach = h * 0.5f;
            list->AddRectFilled(ImVec2(c.x - arm, c.y - reach), ImVec2(c.x + arm, c.y + reach), chrome, arm * 0.6f);
            list->AddRectFilled(ImVec2(c.x - reach, c.y - arm), ImVec2(c.x + reach, c.y + arm), chrome, arm * 0.6f);
            if (direction.x != 0 || direction.y != 0) {
                const ImVec2 tip(c.x + direction.x * reach, c.y + direction.y * reach);
                const ImVec2 lo(std::min(c.x, tip.x) - (direction.y != 0 ? arm : 0), std::min(c.y, tip.y) - (direction.x != 0 ? arm : 0));
                const ImVec2 hi(std::max(c.x, tip.x) + (direction.y != 0 ? arm : 0), std::max(c.y, tip.y) + (direction.x != 0 ? arm : 0));
                list->AddRectFilled(lo, hi, fade(kRed), arm * 0.6f);
            }
        }
        return h;
    }
    if (n == "LS" || n == "RS") {  // a stick pressed: ring, centre and letter
        const char letter[2] = {n[0], 0};
        const float letter_size = h * 0.55f;
        const ImVec2 s = measure(body_bold_, letter_size, letter);
        if (draw) {
            const ImVec2 c(at.x + h / 2, cy);
            list->AddCircle(c, h * 0.46f, chrome, 0, h * 0.09f);
            list->AddCircleFilled(c, h * 0.22f, chrome);
            list->AddCircle(c, h * 0.3f, chrome, 0, h * 0.05f);
            list->AddText(body_bold_, letter_size, ImVec2(at.x + h + h * 0.12f, cy - s.y / 2), fade(kInk), letter);
        }
        return h + h * 0.12f + s.x;
    }
    if (n.rfind("L ", 0) == 0 || n.rfind("R ", 0) == 0) {  // a stick tilted in its direction, with its letter
        const char letter[2] = {n[0], 0};
        const float letter_size = h * 0.55f;
        const ImVec2 s = measure(body_bold_, letter_size, letter);
        if (draw) {
            const ImVec2 c(at.x + h / 2, cy);
            list->AddCircle(c, h * 0.46f, chrome, 0, h * 0.09f);
            list->AddCircleFilled(ImVec2(c.x + direction.x * h * 0.17f, c.y + direction.y * h * 0.17f), h * 0.22f, chrome);
            list->AddText(body_bold_, letter_size, ImVec2(at.x + h + h * 0.12f, cy - s.y / 2), fade(kInk), letter);
        }
        return h + h * 0.12f + s.x;
    }
    // Anything else: the name in a chrome pill.
    const ImVec2 s = measure(body_bold_, h * 0.62f, name);
    const float w = std::max(h * 1.1f, s.x + h * 0.5f);
    if (draw) list->AddRectFilled(at, ImVec2(at.x + w, at.y + h), chrome, h / 2);
    label(name, at.x + w / 2, h * 0.62f, ink);
    return w;
}

void Launcher::resume() {
    if (resuming_) return;
    resuming_ = true;
    resume_since_ = now_;
}

// The game stops while the menu is open; so do the controllers' motors.
void Launcher::stop_rumble() {
    if (!xinput_set_state_) return;
    XINPUT_VIBRATION still{};
    for (DWORD i = 0; i < 4; ++i) xinput_set_state_(i, &still);
}

void Launcher::page_paused() {
    const Texts& t = T();
    title(t.paused);
    lead(t.paused_lead);
    status(pad_connected_, pad_connected_ ? t.pad_on : t.pad_off, pad_connected_ ? t.pad_on_sub : t.pad_off_sub, nullptr, nullptr);
    char summary[160];
    const int preset = quality_preset();
    const char* quality = preset == 0 ? t.original : preset == 1 ? t.balanced : preset == 2 ? t.high : t.custom;
    std::snprintf(summary, sizeof(summary), "%s \xC2\xB7 %.0f fps \xC2\xB7 %s %s",
                  setting("widescreen") >= 2 ? "21:9" : setting("widescreen") != 0 ? "16:9" : "4:3",
                  setting("frame_rate") >= 120 ? 120.0f : setting("frame_rate") >= 60 ? 60.0f : 30.0f, t.quality, quality);
    if (status(true, summary, setting("effects") != 0 ? t.effects_sub : t.effects, t.edit, "##edit")) {
        page_ = Page::kSettings;
        page_since_ = now_;
    }
    if (restart_pending() && status(false, t.restart_needed, t.restart_lead, t.restart_now, "##restart", true)) {
        restart_game();
    }
    ImGui::SetCursorScreenPos(ImVec2(origin_.x, origin_.y + cursor_));
    if (big_button(t.back_to_game, "##resume", false)) resume();
}

void Launcher::page_exit() {
    const Texts& t = T();
    title(in_game_ ? t.exit_game : t.quit);
    if (in_game_) lead(t.exit_lead);
    else cursor_ += px(20);
    if (big_button(t.exit_now, "##exit", false)) {
        if (!in_game_) {
            done_ = true;
            return;
        }
        log_line("game menu: exit");
        end_process(0);
    }
}

// In the game menu: the launcher again, as at the start (back_to_launcher).
void Launcher::page_launcher() {
    const Texts& t = T();
    title(t.back_to_launcher);
    lead(t.back_to_launcher_sub);
    if (big_button(t.back_to_launcher_button, "##back_to_launcher", false)) back_to_launcher();
}

void Launcher::frame_in_game(float now) {
    const Texts& t = T();
    const ImVec2 screen(static_cast<float>(width_), static_cast<float>(height_));
    const float since = now - start_time_;

    // The paused game, darker, and darkest under the menu on the left.
    const float dim = ease_out(since / 0.3f);
    ImDrawList* back = ImGui::GetBackgroundDrawList();
    back->AddRectFilled(ImVec2(0, 0), screen, IM_COL32(0, 0, 0, static_cast<int>(120 * dim)));
    const ImU32 shade = IM_COL32(4, 4, 6, static_cast<int>(210 * dim)), clear = IM_COL32(4, 4, 6, 0);
    back->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(screen.x * 0.55f, screen.y), shade, clear, clear, shade);

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(screen);
    ImGui::Begin("##game_menu", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollWithMouse);
    list_ = ImGui::GetWindowDrawList();
    // The launcher's entrance, twice as quick.
    header(since * 2);
    const char* labels[] = {t.resume, t.settings, t.controls, t.menu_launcher, t.quit};
    const Page targets[] = {Page::kPlay, Page::kSettings, Page::kControls, Page::kLauncher, Page::kQuit};
    side_menu(now, since * 2, labels, targets, 5);
    panel(now, since * 2);
    bottom_bar(since * 2);
    g_alpha = 1;
    ImGui::End();

    // Back: from the page to the menu, then to the pause page, then to the game. Start resumes from anywhere.
    if (rebinding_ < 0 && !resuming_ && cancel_frame_ != ImGui::GetFrameCount()) {
        if (ImGui::IsKeyPressed(ImGuiKey_Escape) || ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight)) {
            if (!menu_has_focus_) {
                back_to_menu();
            } else if (page_ != Page::kPlay) {
                page_ = Page::kPlay;
                menu_cursor_ = 0;
                page_since_ = now;
            } else {
                resume();
            }
        }
        if (ImGui::IsKeyPressed(ImGuiKey_GamepadStart)) resume();
    }
    leave_page_on_left();
}

constexpr float kMenuHintEnd = 10;  // seconds after the game's first frame

// "F1 · Back+Start: in-game menu" in the top left corner while the game starts, fading in and out.
void Launcher::draw_menu_hint(float now) {
    g_alpha = std::clamp(std::min(now - 1.0f, kMenuHintEnd - now) / 0.6f, 0.0f, 1.0f);
    const float size = std::max(15.0f, px(20)), pad = size * 0.45f;
    const char* label = T().menu_key;
    ImDrawList* list = ImGui::GetForegroundDrawList();
    const ImVec2 f1_size = body_bold_->CalcTextSizeA(size, FLT_MAX, 0, "F1");
    const ImVec2 or_size = body_->CalcTextSizeA(size, FLT_MAX, 0, "\xC2\xB7");
    const ImVec2 plus_size = body_->CalcTextSizeA(size, FLT_MAX, 0, "+");
    const ImVec2 label_size = body_->CalcTextSizeA(size, FLT_MAX, 0, label);
    const float icon_h = size * 1.15f;
    const float back_w = pad_icon(list, "Back", ImVec2(0, 0), icon_h, false), start_w = pad_icon(list, "Start", ImVec2(0, 0), icon_h, false);
    const float keys_w = f1_size.x + pad * 1.2f + pad * 0.8f + or_size.x + pad * 0.8f + back_w + pad * 0.4f + plus_size.x + pad * 0.4f + start_w;
    const ImVec2 a(px(32), px(28));
    const ImVec2 b(a.x + keys_w + label_size.x + pad * 5, a.y + f1_size.y + pad * 2);
    list->AddRectFilled(a, b, fade(IM_COL32(8, 8, 10, 190)), size * 0.25f);
    list->AddRectFilled(a, ImVec2(a.x + size * 0.18f, b.y), fade(kRed));
    float x = a.x + pad * 1.5f;
    const float text_y = a.y + pad, icon_y = a.y + pad + f1_size.y / 2 - icon_h / 2;
    list->AddRectFilled(ImVec2(x, a.y + pad * 0.6f), ImVec2(x + f1_size.x + pad * 1.2f, b.y - pad * 0.6f), fade(kChrome), size * 0.2f);
    list->AddText(body_bold_, size, ImVec2(x + pad * 0.6f, text_y), fade(IM_COL32(6, 6, 7, 255)), "F1");
    x += f1_size.x + pad * 1.2f + pad * 0.8f;
    list->AddText(body_, size, ImVec2(x, text_y), fade(kDim), "\xC2\xB7");
    x += or_size.x + pad * 0.8f;
    x += pad_icon(list, "Back", ImVec2(x, icon_y), icon_h) + pad * 0.4f;
    list->AddText(body_, size, ImVec2(x, text_y), fade(kInk), "+");
    x += plus_size.x + pad * 0.4f;
    x += pad_icon(list, "Start", ImVec2(x, icon_y), icon_h);
    list->AddText(body_, size, ImVec2(x + pad * 1.4f, text_y), fade(kInk), label);
    g_alpha = 1;
}

// Frames per second in the top right corner (setting fps_counter): the game's frames, not the presents.
void Launcher::draw_frame_counter(float now) {
    const uint32_t frames = nv2a_frames_shown();
    if (counted_since_ < 0 || now < counted_since_) {
        counted_since_ = now;
        counted_frames_ = frames;
    } else if (now - counted_since_ >= 0.5f) {
        frames_per_second_ = static_cast<float>(frames - counted_frames_) / (now - counted_since_);
        counted_since_ = now;
        counted_frames_ = frames;
    }
    char label[24];
    std::snprintf(label, sizeof(label), "%.0f FPS", frames_per_second_);
    const float size = std::max(16.0f, px(22));
    const ImVec2 extent = body_bold_->CalcTextSizeA(size, FLT_MAX, 0, label);
    const ImVec2 at(static_cast<float>(width_) - extent.x - size, size * 0.6f);
    ImDrawList* list = ImGui::GetForegroundDrawList();
    list->AddRectFilled(ImVec2(at.x - size * 0.4f, at.y - size * 0.2f),
                        ImVec2(at.x + extent.x + size * 0.4f, at.y + extent.y + size * 0.2f), IM_COL32(0, 0, 0, 150), size * 0.2f);
    list->AddText(body_bold_, size, at, kInk, label);
}

void Launcher::overlay(ID3D11Device* device, ID3D11DeviceContext* context, ID3D11RenderTargetView* target, UINT width,
                       UINT height) {
    if (!device_) {  // the first frame: ImGui on the renderer's device
        std::lock_guard<std::recursive_mutex> lock(g_ui_mutex);
        device_ = device;
        context_ = context;
        QueryPerformanceCounter(&clock_start_);
        start_imgui();
        log_line("game menu: ready (F1, or Back+Start on a controller)");
    }
    LARGE_INTEGER frequency, counter;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&counter);
    const float now = static_cast<float>(counter.QuadPart - clock_start_.QuadPart) / static_cast<float>(frequency.QuadPart);
    now_ = now;
    input_menu_combo_poll();  // Back+Start, at the frame rate rather than the game's polling pace

    if (toggle_requested_.exchange(false)) {
        if (visible_) {
            resume();
        } else {
            open_requested_ = true;
        }
    }
    if (open_requested_.exchange(false) && !visible_) {
        visible_ = true;
        resuming_ = false;
        page_ = Page::kPlay;
        page_since_ = start_time_ = now;
        rebinding_ = -1;
        menu_has_focus_ = true;
        menu_cursor_ = 0;
        game_pause(true);
        stop_rumble();
        opening_buttons_held_ = true;
        std::lock_guard<std::recursive_mutex> lock(g_ui_mutex);
        ImGui::GetIO().ClearInputKeys();  // the key that opened the menu, and keys held in the game
        log_line("game menu: open");
    }
    if (visible_ && resuming_ && (closing_inputs_released(xinput_get_state_) || now - resume_since_ > 1.5f)) {
        visible_ = false;
        resuming_ = false;
        g_capturing = false;
        counted_since_ = -1;
        game_pause(false);
        log_line("game menu: closed");
    }
    const bool counter_on = setting("fps_counter") != 0;
    const bool hint_on = now < kMenuHintEnd;  // how to open the menu, for the first seconds of the game
    if (!visible_ && !counter_on && !hint_on) return;

    width_ = width;
    height_ = height;
    scale_ = launcher_scale(static_cast<float>(width), static_cast<float>(height));
    upload_art();
    {
        std::lock_guard<std::recursive_mutex> lock(g_ui_mutex);
        configure_navigation();
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        poll_gamepads(now);
        ImGui::NewFrame();
        if (visible_) {
            frame_in_game(now);
        } else {
            if (counter_on) draw_frame_counter(now);
            if (hint_on) draw_menu_hint(now);
        }
        ImGui::Render();
    }
    context->OMSetRenderTargets(1, &target, nullptr);
    const D3D11_VIEWPORT viewport{0, 0, static_cast<float>(width), static_cast<float>(height), 0, 1};
    context->RSSetViewports(1, &viewport);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

std::optional<GameDisc> Launcher::run(bool questions_only) {
    questions_only_ = questions_only;
    if (!start_graphics()) {
        log_line("launcher: Direct3D 11 is not available; asking for the disc with dialogs");
        stop_graphics();
        return open_game_disc(exe_directory_);
    }
    nv2a_set_window_hook(window_hook);
    system_ = detect_system(window_);
    if (system_.height > 0) {
        char line[192];
        std::snprintf(line, sizeof(line), "%s \xC2\xB7 %llu GB \xC2\xB7 %dx%d \xC2\xB7 %d Hz", system_.gpu.c_str(),
                      static_cast<unsigned long long>(system_.video_gigabytes()), system_.width,
                      system_.height, system_.hz);
        system_line_ = line;
    }
    if (settings_file_new()) apply_auto();  // a first start: fitted to this PC
    disc_ = find_game_disc(exe_directory_, disc_problem_);
    move_prompt_ = old_data_in_use();
    other_saves_ = pending_other_saves();
    read_saves();
    wizard_ = !disc_ || move_prompt_ || other_saves_;
    focus_panel_ = move_prompt_ || other_saves_;  // Move now, or Copy my saves, already selected: one press of A
    if (setting("check_updates") != 0) update_thread_ = std::thread(check_for_updates, &updates_);
    std::error_code no_helper;
    if (std::filesystem::exists(program_directory() / L"upscale64.exe", no_helper)) {
        dlss_thread_ = std::thread([this] { dlss_ready_ = dlss_available() ? 1 : 0; });
    } else {
        dlss_ready_ = -2;  // experimental: the rows only where upscale64.exe is (not in the release packages yet)
    }
    char page[16] = {};  // SM2_LAUNCHER_PAGE=settings|controls|about: test screenshots
    if (GetEnvironmentVariableA("SM2_LAUNCHER_PAGE", page, sizeof(page)) && !wizard_) {
        page_ = !std::strcmp(page, "settings") ? Page::kSettings : !std::strcmp(page, "controls") ? Page::kControls
                : !std::strcmp(page, "about") ? Page::kAbout : Page::kPlay;
        char tab[4] = {};  // SM2_LAUNCHER_TAB=0..4: the settings tab
        if (GetEnvironmentVariableA("SM2_LAUNCHER_TAB", tab, sizeof(tab))) settings_tab_ = std::clamp(std::atoi(tab), 0, 4);
    }
    music_ = std::make_unique<LauncherMusic>();
    log_line("launcher: open (%s)%s", disc_ ? "disc found" : "first-run guide", other_saves_ ? ", saves found in another folder" : "");

    LARGE_INTEGER frequency, start, now;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&start);
    float last = 0;
    while (!done_) {
        QueryPerformanceCounter(&now);
        const float time = static_cast<float>(now.QuadPart - start.QuadPart) / static_cast<float>(frequency.QuadPart);
        const float dt = std::min(time - last, 0.1f);
        last = time;
        if (IsIconic(window_)) {
            music_->update(dt, 0);
            Sleep(30);
            continue;
        }
        music_->update(dt, setting("launcher_mute") != 0 ? 0.0f : 1.0f);
        resize_if_needed();
        upload_art();
        {
            std::lock_guard<std::recursive_mutex> lock(g_ui_mutex);
            configure_navigation();
            ImGui_ImplDX11_NewFrame();
            ImGui_ImplWin32_NewFrame();
            poll_gamepads(time);
            ImGui::NewFrame();
            if (start_time_ == 0) start_time_ = page_since_ = time;
            frame(time, dt);
            ImGui::Render();
        }
        draw_background(time);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        swap_chain_->Present(1, 0);
        if (install_requested_) {  // outside the lock, like the dialogs
            install_requested_ = false;
            install_update();
        }
        if (choose_disc_requested_) {  // outside the lock: see choose_disc
            choose_disc_requested_ = false;
            run_disc_dialog();
        }
    }
    log_line("launcher: %s", play_ ? "play" : "quit");
    stop_graphics();
    return play_ ? std::move(disc_) : std::nullopt;
}

Launcher* g_game_menu = nullptr;  // start_game_menu; lives as long as the game
bool g_game_window_was_active = false;  // the game window has been in front (game_window_hook)

// The game window's messages: F1 opens and closes the menu, the window going to the background opens it (setting
// pause_in_background); while it is open, the launcher's input handling.
bool game_window_hook(HWND window, UINT message, WPARAM wparam, LPARAM lparam, LRESULT* result) {
    if (message == WM_KEYDOWN && wparam == VK_F1 && !g_capturing) {
        if (!(lparam & (1 << 30))) g_game_menu->request_toggle();  // not on auto-repeat
        *result = 0;
        return true;
    }
    // Only once the window has been in front: under Wine/XWayland it may open without focus and be told so at once,
    // which paused the game before it was ever shown (mc3port issue 49).
    if (message == WM_ACTIVATEAPP && wparam) g_game_window_was_active = true;
    if (message == WM_ACTIVATEAPP && !wparam && g_game_window_was_active && setting("pause_in_background") != 0)
        g_game_menu->request_open();
    return g_game_menu->visible() && window_hook(window, message, wparam, lparam, result);
}

void draw_game_menu(ID3D11Device* device, ID3D11DeviceContext* context, ID3D11RenderTargetView* target, uint32_t width,
                    uint32_t height) {
    g_game_menu->overlay(device, context, target, width, height);
}

}  // namespace

std::optional<GameDisc> run_launcher(HWND window, const std::filesystem::path& exe_directory, bool questions_only) {
    Launcher launcher(window, exe_directory);
    return launcher.run(questions_only);
}

void start_game_menu(HWND window, const std::filesystem::path& disc_path) {
    g_game_menu = new Launcher(window, program_directory(), true);
    g_game_menu->set_disc_path(disc_path);
    g_game_window_was_active = GetForegroundWindow() == window;  // the launcher's window, often already in front
    nv2a_set_window_hook(game_window_hook);
    renderer_set_overlay(draw_game_menu);
}

void game_menu_open() {
    if (g_game_menu) g_game_menu->request_open();
}

}  // namespace xport::pc
