'use strict';

const fs = require('node:fs/promises');
const path = require('node:path');
const ini = require('./ini.cjs');

// The launcher uses different locale tokens from the in-game archives.
// English is already part of the settings schema. Only the display strings
// change, never the stored keys, option values or the shared schema.
const panels = {
  es: {
    Lightning: ['Panel de rayos', 'En la Llanura de los Rayos, pulsa L3 para alternar entre compacto, completo y apagado. Se guarda el último modo.'],
    Bestiary: ['Bestiario de capturas', 'Pulsa R3 para ver a la derecha los monstruos de la zona y cuántos has capturado. Cierra con R3 o Círculo/B.'],
    LightningCorner: ['Posición del panel de rayos', 'Elige una esquina superior. Al abrir el bestiario, el contador pasa a la izquierda.'],
    left: 'Arriba a la izquierda', right: 'Arriba a la derecha',
    restart: 'Se aplica al volver a iniciar el juego', modified: 'MODIFICADO'
  },
  fr: {
    Lightning: ['Compteur de foudre', 'Dans la plaine foudroyée, appuyez sur L3 pour choisir le mode compact, complet ou désactivé. Le dernier mode est mémorisé.'],
    Bestiary: ['Bestiaire des captures', 'Appuyez sur R3 pour afficher à droite les monstres de la zone et vos captures. Fermez avec R3 ou Cercle/B.'],
    LightningCorner: ['Position du compteur', 'Choisissez un coin supérieur. Quand le bestiaire est ouvert, le compteur passe à gauche.'],
    left: 'En haut à gauche', right: 'En haut à droite',
    restart: 'Au prochain démarrage du jeu', modified: 'MODIFIÉ'
  },
  de: {
    Lightning: ['Blitzzähler', 'Mit L3 wechselst du in der Donnersteppe zwischen kompakter und voller Anzeige oder schaltest sie aus. Die Auswahl wird gespeichert.'],
    Bestiary: ['Bestiarium', 'Mit R3 siehst du rechts die Monster im Gebiet und wie viele du gefangen hast. Mit R3 oder Kreis/B schließen.'],
    LightningCorner: ['Position des Blitzzählers', 'Wähle eine obere Ecke. Wenn das Bestiarium geöffnet ist, erscheint der Zähler links.'],
    left: 'Oben links', right: 'Oben rechts',
    restart: 'Beim nächsten Spielstart aktiv', modified: 'GEÄNDERT'
  },
  it: {
    Lightning: ['Contatore dei fulmini', 'Nella piana dei lampi premi L3 per scegliere la modalità compatta, completa o disattivata. La scelta viene salvata.'],
    Bestiary: ['Bestiario delle catture', 'Premi R3 per vedere a destra i mostri della zona e le tue catture. Chiudi con R3 o Cerchio/B.'],
    LightningCorner: ['Posizione del contatore', 'Scegli un angolo in alto. Quando apri il bestiario, il contatore si sposta a sinistra.'],
    left: 'In alto a sinistra', right: 'In alto a destra',
    restart: 'Al prossimo avvio del gioco', modified: 'MODIFICATO'
  },
  jp: {
    Lightning: ['雷避けカウンター', '雷平原でL3を押すと、簡易表示、詳細表示、非表示の順に切り替わります。最後の設定が保存されます。'],
    Bestiary: ['モンスターリスト', 'R3でこの地域のモンスターとつかまえた数を画面右側に表示します。R3か○／Bで閉じます。'],
    LightningCorner: ['カウンターの表示位置', '画面上部の左右を選びます。モンスターリストを開くとカウンターは左側に移ります。'],
    left: '左上', right: '右上', restart: '次回のゲーム起動時に反映', modified: '変更済み'
  },
  kr: {
    Lightning: ['번개 회피 횟수', '번개 평원에서 L3을 눌러 간략 표시, 상세 표시, 끄기 중에서 선택합니다. 마지막 설정이 저장됩니다.'],
    Bestiary: ['몬스터 도감', 'R3을 누르면 이 지역의 몬스터와 포획 수가 오른쪽에 표시됩니다. R3 또는 ○/B로 닫습니다.'],
    LightningCorner: ['회피 횟수 표시 위치', '화면 상단의 위치를 선택합니다. 도감을 열면 왼쪽으로 이동합니다.'],
    left: '왼쪽 위', right: '오른쪽 위', restart: '다음 게임 실행 시 적용', modified: '수정됨'
  },
  ch: {
    Lightning: ['閃避落雷計數器', '在落雷平原按下L3可切換簡易顯示、詳細顯示或關閉，並保留上次的設定。'],
    Bestiary: ['魔物一覽', '按下R3即可在畫面右側查看此區域的魔物和捕捉數。按下R3或○／B可關閉。'],
    LightningCorner: ['計數器位置', '選擇畫面上方的顯示位置。開啟魔物一覽時，計數器會移至左側。'],
    left: '左上方', right: '右上方', restart: '下次啟動遊戲時生效', modified: '已修改'
  }
};

async function panelLanguage(documents, prefix) {
  const roots = prefix
    ? ['Documents', 'My Documents'].map((name) => path.join(prefix, 'drive_c', 'users', 'steamuser', name))
    : [documents];
  for (const root of roots) {
    if (!root) continue;
    const file = path.join(root, 'SQUARE ENIX', 'FINAL FANTASY X&X-2 HD Remaster', 'GameSetting.ini');
    try {
      const stat = await fs.stat(file);
      if (!stat.isFile() || stat.size > 65536) continue;
      const settings = ini.parse(await fs.readFile(file));
      const code = ini.get(settings, '', 'Language')?.toLowerCase();
      return Object.hasOwn(panels, code) ? panels[code] : null;
    } catch { /* Missing or unreadable preferences use the English schema. */ }
  }
  return null;
}

module.exports = { panelLanguage };
