// SPDX-License-Identifier: GPL-3.0-or-later
// The words of the port's own page. The game has its own.
const WORDS = {
  loading: ['Laden', 'Loading', 'Laden'],
  loadFailed: ['Het laden is mislukt. Controleer de verbinding.', 'Loading failed. Check the connection.', 'Das Laden ist fehlgeschlagen. Prüfe die Verbindung.'],
  retry: ['Opnieuw proberen', 'Try again', 'Erneut versuchen'],
  busy: ['De server is druk. Het spel wacht even en gaat dan verder.', 'The server is busy. The game waits a moment and then goes on.', 'Der Server ist ausgelastet. Das Spiel wartet kurz und geht dann weiter.'],
  failed: ['Er ging iets mis en het spel is gestopt.', 'Something went wrong and the game stopped.', 'Etwas ist schiefgegangen und das Spiel wurde beendet.'],
  noWebGL: ['Deze browser kan het spel niet tekenen: WebGL 2 ontbreekt.', 'This browser can’t draw the game: WebGL 2 is missing.', 'Dieser Browser kann das Spiel nicht zeichnen: WebGL 2 fehlt.'],
  restart: ['Opnieuw starten', 'Restart', 'Neu starten'],
  settings: ['Instellingen', 'Settings', 'Einstellungen'],
  close: ['Sluiten', 'Close', 'Schließen'],
  picture: ['Beeld', 'Picture', 'Bild'],
  resolution: ['Resolutie', 'Resolution', 'Auflösung'],
  auto: ['Automatisch (scherm)', 'Automatic (screen)', 'Automatisch (Bildschirm)'],
  scale: ['Renderschaal', 'Render scale', 'Renderskalierung'],
  msaa: ['Randen gladmaken (MSAA)', 'Smooth edges (MSAA)', 'Kantenglättung (MSAA)'],
  off: ['Uit', 'Off', 'Aus'],
  on: ['Aan', 'On', 'An'],
  automatic: ['Automatisch', 'Automatic', 'Automatisch'],
  drawnAt: ['Getekend op {w} × {h}, schaal {s}, {m}', 'Drawn at {w} × {h}, scale {s}, {m}', 'Gezeichnet mit {w} × {h}, Skalierung {s}, {m}'],
  noMsaa: ['zonder MSAA', 'no MSAA', 'ohne MSAA'],
  limitSize: ['De videokaart kan niet groter dan {n} pixels tekenen.', 'The graphics card can’t draw larger than {n} pixels.', 'Die Grafikkarte kann nicht größer als {n} Pixel zeichnen.'],
  limitMemory: ['Zo groot past niet in het videogeheugen; de schaal is verlaagd.', 'That doesn’t fit in video memory; the scale was lowered.', 'So groß passt es nicht in den Grafikspeicher; die Skalierung wurde verringert.'],
  limitSamples: ['MSAA {a}× kan hier niet; het is nu {b}.', 'MSAA {a}× isn’t possible here; it is now {b}.', 'MSAA {a}× ist hier nicht möglich; jetzt ist es {b}.'],
  fps: ['Beeldjes per seconde tonen', 'Show FPS counter', 'Bilder pro Sekunde anzeigen'],
  fullscreen: ['Volledig scherm', 'Full screen', 'Vollbild'],
  sound: ['Geluid', 'Sound', 'Ton'],
  volume: ['Volume', 'Volume', 'Lautstärke'],
  mute: ['Geluid uit', 'Mute', 'Ton aus'],
  controls: ['Besturing', 'Controls', 'Steuerung'],
  touch: ['Aanraakbediening', 'Touch controls', 'Touch-Steuerung'],
  deadzone: ['Dode zone van de controller', 'Controller dead zone', 'Tote Zone des Controllers'],
  skipButton: ['Overslaanknop tonen', 'Show skip button', 'Überspringen-Knopf anzeigen'],
  skip: ['Overslaan', 'Skip', 'Überspringen'],
  keys: ['Toetsen en knoppen', 'Keys and buttons', 'Tasten und Knöpfe'],
  action: ['Actie', 'Action', 'Aktion'],
  keyboard: ['Toetsenbord', 'Keyboard', 'Tastatur'],
  controller: ['Controller', 'Controller', 'Controller'],
  steer: ['Sturen, gas en achteruit', 'Steer, throttle and reverse', 'Lenken, Gas und rückwärts'],
  lookBack: ['Achteromkijken', 'Look back', 'Nach hinten schauen'],
  camera: ['Camera', 'Camera', 'Kamera'],
  pause: ['Pauze', 'Pause', 'Pause'],
  leave: ['Stoppen of terug', 'Stop or back', 'Beenden oder zurück'],
  back: ['Terug', 'Back', 'Zurück'],
  hide: ['Knoppen van de port verbergen of tonen', 'Hide or show the port’s buttons', 'Knöpfe des Ports aus- oder einblenden'],
  hideTouch: ['Drie vingers', 'Three fingers', 'Drei Finger'],
  play: ['Spelen', 'Play', 'Spielen'],
  about: ['Over deze port', 'About this port', 'Über diesen Port'],
  playerName: ['Naam', 'Name', 'Name'],
  erase: ['Wissen', 'Delete', 'Löschen'],
  done: ['Klaar', 'Done', 'Fertig'],
  space: ['Spatie', 'Space', 'Leertaste'],
  notSaved: ['Deze browser bewaart geen gegevens. Je voortgang blijft alleen tot je de pagina sluit.', 'This browser doesn’t keep data. Your progress lasts only until you close the page.', 'Dieser Browser speichert keine Daten. Dein Fortschritt bleibt nur, bis du die Seite schließt.'],
  turbo: ['Turbo', 'Turbo', 'Turbo'],
  handbrake: ['Handrem', 'Handbrake', 'Handbremse'],
  yes: ['Ja', 'Yes', 'Ja'],
  no: ['Nee', 'No', 'Nein'],
  pointer: ['aanwijzer', 'pointer', 'Zeiger'],
  openStage: ['Etappe', 'Stage', 'Etappe'],
  developer: ['Testmodus van de makers', 'The makers’ test mode', 'Testmodus der Entwickler'],
  developerNote: ['Hiermee rijd je meteen een etappe. Races van hieruit worden niet bewaard; na afloop kom je terug bij het beginscherm.', 'This starts a stage right away. Races from here are not saved; afterwards you return to the start screen.', 'Damit fährst du sofort eine Etappe. Rennen von hier werden nicht gespeichert; danach kommst du zum Startbildschirm zurück.'],
  tweak: ['Testtoetsen (M tegenstander volgen, + en − zoom, D instrumenten, F11 en F12)', 'Test keys (M follow an opponent, + and − zoom, D instruments, F11 and F12)', 'Testtasten (M Gegner folgen, + und − Zoom, D Anzeigen, F11 und F12)'],
  aboutText: ['Spel: Davilex, 2000. Gebaseerd op de decompilatie van Vakantie Racer door NL Retro Decomps (GPL-3.0). Uitgebreid en voor de browser gemaakt door NostalgiaRealm.', 'Game: Davilex, 2000. Based on the Vakantie Racer decompilation by NL Retro Decomps (GPL-3.0). Extended and made for the browser by NostalgiaRealm.', 'Spiel: Davilex, 2000. Basiert auf der Vakantie-Racer-Dekompilierung von NL Retro Decomps (GPL-3.0). Erweitert und für den Browser umgesetzt von NostalgiaRealm.'],
  licence: ['Licentie en broncode', 'License and source code', 'Lizenz und Quellcode'],
  chooseVersion: ['Waar ga je heen op vakantie?', 'Where are you going on holiday?', 'Wohin geht die Urlaubsreise?'],
  otherVersion: ['Andere taal kiezen', 'Choose another language', 'Andere Sprache wählen'],
  wheel: ['Stuur: links en rechts sturen, omhoog gas geven, omlaag remmen en achteruit', 'Steering wheel: left and right to steer, up for throttle, down to brake and reverse', 'Lenkrad: links und rechts lenken, hoch für Gas, runter zum Bremsen und rückwärts'],
  keysNote: ['Te veranderen bij Opties in het spel.', 'Can be changed in the game’s own options.', 'In den Optionen des Spiels änderbar.'],
  choose: ['Kiezen in het menu', 'Choose in the menu', 'Im Menü wählen'],
  horn: ['Claxon', 'Horn', 'Hupe'],
  help: ['Help', 'Help', 'Hilfe'],
  print: ['Afdrukken', 'Print', 'Drucken'],
  touchCursor: ['Vinger beweegt de aanwijzer in het menu', 'Finger moves the pointer in the menu', 'Finger bewegt den Zeiger im Menü'],
  touchHint: ['Schuif om de aanwijzer te bewegen, tik om te klikken. Even vasthouden en dan schuiven sleept.', 'Slide to move the pointer, tap to click. Hold still, then slide to drag.', 'Wische, um den Zeiger zu bewegen, tippe zum Klicken. Kurz halten und dann wischen zieht.'],
};

export const LANGUAGES = ['nl', 'en', 'de'];
let index = 0;

export function setLanguage(code) {
  index = Math.max(0, LANGUAGES.indexOf(code));
  document.documentElement.lang = LANGUAGES[index];
}

export const decimal = (n) => (index === 1 ? String(n) : String(n).replace('.', ','));

export function t(key, values = {}) {
  return WORDS[key][index].replace(/\{(\w+)\}/g, (_, name) => values[name]);
}
