# 婧愮爜璇存槑锛堟渶缁堢増锛?
> 浣嶇疆锛歚02_婧愮爜/`  
> 閫傜敤鍥轰欢锛欻OST v1.8銆丒NV v1.2銆丄CT v1.2  
> 鐩爣锛氳鏄庢瘡涓枃浠垛€滃仛浠€涔堛€佹€庝箞瀹炵幇銆佷负浠€涔堣繖涔堝啓鈥濓紝鑰屼笉鏄彧鍒楁枃浠跺悕銆?
---

## 1. 鍏堢湅鏁翠綋

### 1.1 涓夊潡鏉垮叡鐢ㄤ竴涓唬鐮佹鏋?
`hal_entry.c` 椤堕儴鐢ㄧ紪璇戝畯閫夋嫨瑙掕壊锛?
```c
#define BOARD_ROLE  ROLE_HOST   // 0=HOST, 1=ENV, 2=ACT
```

`hal_entry()` 鍙仛鍥涗欢浜嬶細

```c
board_init();       // 鏃堕挓銆佽皟璇曚覆鍙ｃ€佽渹楦ｅ櫒銆丼ysTick
hw_init();          // 鎸夎鑹查厤缃紩鑴氥€丄DC/PWM
selftest_run();     // 鍗忚 + 鎺у埗閫昏緫鑷
host_run() / env_run() / act_run();  // 鍚勮嚜涓诲惊鐜?```

鎵€浠ヤ笁鍧楁澘**涓嶆槸涓夊瀹屽叏涓嶅悓鐨勪唬鐮?*锛岃€屾槸鍚屼竴濂楁鏋舵寜瑙掕壊瑁佸壀銆?
### 1.2 鏈€缁堟簮鐮佺洰褰?
```text
02_婧愮爜/
鈹溾攢 HOST/   鈫?HOST v1.8锛歎I + 璇煶 + 鍐崇瓥
鈹溾攢 ENV/    鈫?ENV v1.2锛欰HT20 + 鍏夋晱 + 闂ㄧ
鈹溾攢 ACT/    鈫?ACT v1.2锛氶鎵?+ 鐏?+ RTC
鈹斺攢 README.md
```

涓変唤婧愮爜鐨勫叕鍏辨枃浠跺熀鏈浉鍚岋紝宸紓闆嗕腑鍦細

- `hal_entry.c`锛氳鑹蹭富寰幆锛?- `app_config.h`锛氳鑹?甯搁噺锛?- `ui.c`锛氬彧鏈?HOST 鏈夊畬鏁村洓椤?UI锛?- `voice.c`锛氬彧鏈?HOST 鏈夎闊筹紱
- `rtc.c`锛氬彧鏈?ACT 鏈?RTC锛?- `node_ui.c`锛欵NV/ACT 鐨勬湰鍦?OLED 椤甸潰銆?
---

## 2. 鍚姩娴佺▼

### 2.1 `board_init()`

鏂囦欢锛歚board.c`

鍋氬洓浠朵簨锛?
1. 搴旂敤 FSP 鐢熸垚鐨勫紩鑴氶厤缃紱
2. 鍚姩 **SysTick 1ms**锛?
```c
SysTick_Config(SystemCoreClock / 1000u);
```

3. 閰嶇疆璋冭瘯涓插彛 **UART9 / P109 / P110 / 115200**锛?4. 铚傞福鍣ㄥ厛杈撳嚭楂樼數骞筹紙妯″潡浣庣數骞宠Е鍙戯紝鍏堜笉鍝嶏級銆?
`board_millis()` 杩斿洖 1ms 璁℃暟锛屾墍鏈夎秴鏃躲€佸姩鐢汇€佹帶鍒跺懆鏈熼兘鐢ㄥ畠銆?
### 2.2 `hw_init()`

鏂囦欢锛歚hw.c`

鎸?`BOARD_ROLE` 閰嶇疆锛?
| 瑙掕壊 | 閰嶇疆 |
|---|---|
| HOST | 鎸夐敭 P000 涓婃媺銆丩ED P111銆丄/B 閾捐矾涓插彛 |
| ENV | AHT20 杞欢 I2C銆丄DC AN012/AN013銆侀棬纾?P014銆丩ED |
| ACT | 鐏?P409 杈撳嚭銆侀鎵?P111 浜ょ粰 GPT3銆丅 閾捐矾 |

ENV 鐨?ADC 鍒濆鍖栧繀椤绘寜 FSP 椤哄簭锛?
```c
R_ADC_Open();
R_ADC_ScanCfg();     // 鍙?Open 涓嶄細搴旂敤閫氶亾鎺╃爜
R_ADC_ScanStart();
```

灏?`ScanCfg` 浼氬鑷?ADC 璇讳笉鍒版纭€氶亾锛岃繖鏄箣鍓?LDR 涓€鐩?`LUX---` 鐨勬牴鍥犮€?
### 2.3 `selftest_run()`

鏂囦欢锛歚selftest.c`

涓嶆帴纭欢涔熻兘璺戯紝娴嬭瘯锛?
- CRC8 / 缁勫抚 / 瑙ｆ瀽鍣紱
- 闂ㄥ紑鐏寒銆侀鎵囧熀纭€鍊硷紱
- 楂樻俯鐩爣 100%锛?- 椋庢墖缂撳彉锛?- 鍏抽棬 5 绉掑欢鏃跺叧鐏紱
- AWAY 鍏ㄥ叧锛?- NIGHT 闄愬箙锛?- 甯告俯甯告箍涓嶆姤璀︺€?
涓插彛鎵撳嵃锛?
```text
[TEST] protocol .... PASS
[TEST] control  .... PASS
[TEST] ALL PASS
```

瀹冪殑浣滅敤鏄細**鍏堣瘉鏄庣畻娉曟湰韬病鍧忥紝鍐嶆€€鐤戞帴绾?*銆?
---

## 3. 鍏叡鍩虹灞?
### 3.1 `board.c / board.h`

| 鍔熻兘 | 瀹炵幇 |
|---|---|
| 1ms 鑺傛媿 | SysTick 涓柇绱姞 `s_ms` |
| 璋冭瘯鎵撳嵃 | UART9 闃诲鍙戦€侊紝甯?1s 瓒呮椂淇濇姢 |
| LED | P111 姣?500ms 缈昏浆 |
| 鎸夐敭 | P000锛?0ms 娑堟姈锛涙寜涓?鈮?.2s 鎶ラ暱鎸夛紝鏉炬墜鎶ョ煭鎸?|
| 铚傞福鍣?| 浣庣數骞宠Е鍙戯紱`chirp` 涓ゅ０锛宍alarm` 150ms 鍝?850ms 鍋滃惊鐜?|

鎸夐敭鐨勫叧閿璁★細

- **鏉炬墜鎵嶆姤鐭寜**锛岄伩鍏嶁€滄寜涓嬬灛闂寸炕椤碘€濓紱
- **闀挎寜鍙姤涓€娆?*锛屾澗鎵嬩笉鍐嶈ˉ鐭寜锛?- 闀跨煭鎸変笉浼氫簰鐩告墦鏋躲€?
### 3.2 `comm.c / comm.h`

姣忔潯閾捐矾涓€涓?`link_t`锛?
```c
typedef struct {
    uint8_t id;
    uart_ctrl_t *ctrl;
    const uart_cfg_t *cfg;
    volatile uint16_t head, tail;
    uint8_t buf[128];
    proto_parser_t parser;
    volatile bool tx_busy;
    volatile uint32_t rx_frames, tx_frames, rx_overflow, last_rx_ms;
} link_t;
```

瀹炵幇瑕佺偣锛?
1. **涓柇鍙仛鍏ラ槦**锛歎ART RX 涓柇鎶婂瓧鑺傚杩?128 瀛楄妭鐜舰缂撳啿锛?2. **瑙ｆ瀽鍦ㄤ富寰幆**锛歚comm_poll()` 浠庣幆褰㈢紦鍐插彇瀛楄妭锛屽杺缁欏崗璁姸鎬佹満锛?3. **姣忚矾鐙珛 parser**锛欰/B 涓や釜 `proto_parser_t`锛岄伩鍏嶄袱璺瓧鑺備氦缁囨妸甯ф嫾鍧忥紱
4. **婊＄紦鍐蹭涪鏂板瓧鑺?*锛屼笉瑕嗙洊鏃ф暟鎹紱
5. 鍙戦€佹椂绛?`tx_busy` 娓呴浂锛屾渶闀跨害 200ms锛岄伩鍏嶆绛夛紱
6. 鍙戦€佹垚鍔熸墠绱姞 `tx_frames`銆?
### 3.3 `protocol.c / protocol.h`

甯ф牸寮忥細

```text
AA 55 SRC DST TYPE LEN PAYLOAD CRC8
```

- 澶氬瓧鑺傚皬绔紱
- `LEN` 0~16锛?- CRC8锛氬椤瑰紡 `0x07`锛屽垵鍊?`0x00`锛岃鐩?`SRC/DST/TYPE/LEN/PAYLOAD`锛?- 鏈€澶у抚 23 瀛楄妭銆?
娑堟伅绫诲瀷锛?
| TYPE | 鏂瑰悜 | 浣滅敤 |
|---|---|---|
| `0x01 MSG_BOOT` | 鑺傜偣鈫扝OST | 涓婄數鑷姤瑙掕壊/鐗堟湰 |
| `0x02 MSG_HEARTBEAT` | 鍙屽悜 | 蹇冭烦 |
| `0x10 MSG_ENV_DATA` | ENV鈫扝OST | 9 瀛楄妭鐜鏁版嵁 |
| `0x11 MSG_DOOR_EVT` | ENV鈫扝OST | 闂ㄧ姸鎬佸彉鍖?|
| `0x20 MSG_ACT_CMD` | HOST鈫扐CT | 椋庢墖%/鐏?|
| `0x21 MSG_ACT_STATE` | ACT鈫扝OST | 瀹為檯椋庢墖/鐏?澶辨晥鏍囧織 |

`MSG_ENV_DATA` 鐨?9 瀛楄妭锛?
```text
[0..1] int16 鎺у埗娓╁害 脳100
[2..3] int16 婀垮害 脳100
[4..5] uint16 鍏夌収 0~100
[6..7] int16 AHT20 娓╁害 脳100
[8]    flags锛氶棬寮€/AHT姝ｅ父/NTC姝ｅ父/鍏夌収姝ｅ父
```

鏈€缁?ENV 宸插幓鎺?NTC锛屼絾鍗忚瀛楁淇濈暀锛宍NTC_OK` 涓嶇疆浣嶏紝HOST 涓嶆妸 NTC 褰撴湁鏁堟俯搴︺€?
瑙ｆ瀽鍣ㄦ槸 8 鐘舵€佹満锛?
```text
H1 鈫?H2 鈫?SRC 鈫?DST 鈫?TYPE 鈫?LEN 鈫?DATA 鈫?CRC
```

缁嗚妭锛?
- `AA AA` 鏃朵繚鐣欑浜屼釜 `AA` 浣滀负鏂板抚澶达紱
- `LEN > 16` 鐩存帴涓㈠抚锛?- CRC 閿欑疮鍔?`crc_errors`锛屼笉鎶婂崐甯т氦缁欎笂灞傦紱
- 鍙湁 CRC 姝ｇ‘鎵嶈繑鍥炲畬鏁?`proto_msg_t`銆?
### 3.4 `hw.c / hw.h`

璐熻矗鈥滄妸寮曡剼鍙樻垚澶栬鈥濓細

- 杞欢 I2C 鐨?OLED 寮曡剼鍏堣緭鍑洪珮锛?- 閾捐矾涓插彛寮曡剼璁句负 SCI 澶嶇敤锛?- HOST 鎸夐敭涓婃媺銆丩ED 杈撳嚭锛?- ENV ADC 寮曡剼璁句负 `ANALOG`锛屽惁鍒欒鍒版暟瀛楃數骞筹紱
- ACT 椋庢墖 P111 璁句负 GPT锛岀伅 P409 鏅€氳緭鍑恒€?
鎵ц鍣細

```c
hw_fan_set(percent);
hw_light_set(on);
```

**椋庢墖鏄綆鐢靛钩鏈夋晥**锛?
```c
duty = period / 100 * (100 - percent);
```

0% 杈撳嚭楂橈紙鍏筹級锛?00% 杈撳嚭浣庯紙鍏ㄥ紑锛夈€?
**鐏槸楂樼數骞虫湁鏁?*锛屼笉鍙嶇浉銆?
PWM 棰戠巼 500Hz锛屽師鍥狅細灏忛鎵囧唴閮ㄦ湁椹卞姩鏉匡紝棰戠巼澶珮浼氳杈撳叆鐢靛婊ゆ帀锛岃浆閫熷彉鍖栦笉鏄庢樉銆?
### 3.5 `soft_i2c.c / soft_i2c.h`

GPIO 妯℃嫙 I2C锛?
- 璧峰/鍋滄/璇诲啓瀛楄妭/ACK锛?- 鍗婂懆鏈?4us锛岀害 125kHz锛?- `si2c_probe()` 鍙仛鍦板潃鎺㈡祴锛?- OLED 鍜?AHT20 鍚勬湁涓€鏉＄嫭绔嬫€荤嚎銆?
涓轰粈涔堜笉鐢ㄧ‖浠?I2C锛氳繖涓ら鍣ㄤ欢瀵规椂搴忎笉鎸戝墧锛岃蒋浠?I2C 鏇村鏄撴崲寮曡剼锛屼篃閬垮厤 FSP I2C 閰嶇疆閿欒銆?
### 3.6 `oled.c / oled.h / oledfont.h`

- SSD1306锛?28脳64锛孖2C 0x3C锛?- 鏄惧瓨 `s_fb[8][128]`锛?KB锛?- 鍙戦€佺紦瀛?`s_sent[8][128]`锛岀敤浜庢瘮杈冭剰椤碉紱
- `oled_clear()` 娓呮樉瀛樺苟鎶?`s_flush_page` 澶嶄綅锛?- `oled_flush_step()` 姣忔鍙埛涓€椤碉紝閬垮厤涓€娆?I2C 浼犺緭闃诲澶箙锛?- 瀛椾綋锛?  - `font6x12`锛? 鍒?脳 12 琛岋紱
  - `font8x16`锛? 鍒?脳 16 琛岋紱
  - 鍒椾紭鍏堬紝bit0 鍦ㄦ渶涓婇潰銆?
**鍏抽敭鍧?*锛歚node_ui` 姣忔閲嶇敾鍓嶅繀椤?`oled_clear()`锛屽惁鍒?`s_flush_page` 鍋滃湪 8锛岀姸鎬侀〉姘歌繙鍒蜂笉涓婂幓銆備唬鐮侀噷宸茬粡鎸夎繖涓鍒欏啓銆?
---

## 4. HOST v1.8

鏂囦欢锛歚02_婧愮爜/HOST/`

### 4.1 鐘舵€佺粨鏋?`app.h`

`host_state_t` 淇濆瓨锛?
- `control_t ctrl`锛氭帶鍒剁姸鎬侊紱
- 鐜鍘熷閲忥細`ntc_t_x100 / aht_t_x100 / aht_rh_x100 / lux`锛?- 閾捐矾缁熻锛欰/B 甯ф暟銆丆RC銆佹孩鍑恒€佹渶鍚庢帴鏀舵椂闂达紱
- ACT 鍥炴姤锛歚act_fan / act_light / act_ok / act_failsafe`锛?- 鐣岄潰鐘舵€侊細`page / toast / toast_until / voice_ui_*`銆?
### 4.2 涓诲惊鐜?`host_run()`

椤哄簭闈炲父鍏抽敭锛?
```c
for (;;) {
    now = board_millis();

    while (comm_poll(&g_link_a, &m, now)) host_on_env_msg(&m, now);
    while (comm_poll(&g_link_b, &m, now)) host_on_act_msg(&m, now);

    if (voice_poll(&vc, now)) host_voice_cmd(vc, now);

    if (now - t_ctrl >= 50ms) control_update(&ctrl, now);

    host_send_cmd(false);       // 鏈夊彉鍖栨垨 250ms 鍙戜竴娆?    key = board_key_tick(now);  // 鐭寜缈婚〉/闀挎寜鍒囧満鏅?    board_buzzer_alarm(...);    // 娓╁害/婀垮害/闂ㄧ
    board_buzzer_tick(now);

    // 姣?3 绉掑彂 BOOT 韬唤
    host_refresh_stats(now);
    ui_tick(&s_hs, now);        // 100ms 閲嶇敾
    ui_flush_step();            // 姣忔鍒蜂竴椤?    board_led_tick(now);
}
```

鍒嗗伐锛?
- **閫氫俊**鍦ㄤ富寰幆瑙ｆ瀽锛屼笉鍦ㄤ腑鏂噷鍋氬崗璁紱
- **鎺у埗** 50ms 涓€娆★紝淇濊瘉椋庢墖鏂滃潯骞虫粦锛?- **UI** 100ms 閲嶇敾锛屽埛鏂板垎椤碉紱
- **铚傞福鍣?*姣忚疆 tick锛屼笉闃诲銆?
### 4.3 鏀?ENV 鏁版嵁 `host_on_env_msg()`

澶勭悊涓ょ娑堟伅锛?
1. `MSG_ENV_DATA`锛?   - 瑙ｆ瀽 9 瀛楄妭锛?   - 闂ㄧ姸鎬佸彉鍖栨椂璋冪敤 `control_on_door()`锛?   - 寮€闂ㄦ椂铚傞福鍣?chirp + toast锛?   - 鏇存柊 `aht_ok/ldr_ok/ntc_ok`锛?   - 璋冪敤 `control_apply_env()` 鎶婃俯搴?婀垮害/鍏夌収/闂ㄧ閫佽繘鎺у埗灞傘€?
2. `MSG_DOOR_EVT`锛?   - 闂ㄧ姸鎬佸彉鍖栫珛鍗冲鐞嗭紝涓嶇瓑 9 瀛楄妭鐜甯с€?
### 4.4 鏀?ACT 鐘舵€?`host_on_act_msg()`

`MSG_ACT_STATE` 3 瀛楄妭锛?
```text
[0] 瀹為檯椋庢墖%
[1] 瀹為檯鐏?[2] flags锛歜it0 failsafe
```

HOST 鐢ㄥ畠鍋氶棴鐜樉绀猴紙P2 椤碘€滀笅鍙戝€?vs 瀹為檯鍊尖€濓級锛屽苟鍦?P3 椤垫樉绀?B 閾捐矾甯ф暟銆?
### 4.5 涓嬪彂 ACT 鍛戒护 `host_send_cmd()`

- 鍙?`fan_applied` 鍜?`light`锛?- 鍙湁**鍙樺寲**鎴?*瓒呰繃 250ms**鎵嶅彂锛?- 鍙戦€佹垚鍔熸墠鏇存柊 `last_fan/last_light`锛?- 澶辫触涓嶆洿鏂帮紝涓嬩竴杞細閲嶅彂銆?
### 4.6 鎺у埗绠楁硶 `control.c`

#### 杈撳叆

`control_apply_env()` 鎶婃俯搴︺€佹箍搴︺€佸厜鐓с€侀棬纾佸啓鍏?`control_t`锛屽苟鏇存柊 `t_valid/rh_valid/lux_valid`銆?
鏈€缁堢増鏈細

- 娓╁害/婀垮害鏉ヨ嚜 AHT20锛?- NTC 瀛楁淇濈暀锛屼絾 ENV 寮哄埗鏃犳晥锛?- 鍏夌収鍙樉绀猴紝涓嶅弬涓庤嚜鍔ㄥ紑鐏€?
#### 鎶ヨ

```c
alarm_temp = t_valid && t_x100 >= 3300;   // 33鈩?alarm_humi = rh_valid && rh_x100 >= 8000; // 80%
alarm_door = door_open && now - door_change_ms >= 30000;
```

HOST 涓诲惊鐜細

```c
board_buzzer_alarm(alarm_temp || alarm_humi || alarm_door);
```

#### 鐏?
```c
switch (scene) {
  AUTO: 闂ㄥ紑鈫掍寒锛涘叧闂ㄥ悗 5 绉掑唴浠嶄寒锛涗箣鍚庣伃
  HOME: 甯镐寒
  NIGHT/AWAY: 鐏?}
```

璇煶浼樺厛锛?
```c
if (voice_light_active && now < voice_light_until)
    light = voice_light_on;
else
    voice_light_active = false;
```

#### 椋庢墖娓╁害鐩爣

```c
static uint8_t temp_to_fan(int16_t t_x100) {
    if (t_x100 <= 2600) return 0;
    if (t_x100 >= 3200) return 100;
    return (t_x100 - 2600) * 100 / 600;
}
```

鏁存暟鍚戜笅鍙栨暣锛屾墍浠?30鈩?鏄?66%锛屼笉鏄?65%銆?
#### 鍦烘櫙鐩爣

```c
AUTO:
  fan_base = door_open ? 35 : 0;
  target = max(fan_base, fan_temp);

HOME:
  fan_base = 35;
  target = max(fan_base, fan_temp);

NIGHT:
  target = clamp(fan_temp, 20, 30);

AWAY:
  target = 0;
```

鐒跺悗锛?
```c
if (target > 0 && target < 30 && scene != NIGHT)
    target = 30;   // 灏忛鎵囨渶浣庤捣杞?```

璇煶浼樺厛鍐嶈鐩栵細

```c
if (voice_fan_active && now < voice_fan_until)
    target = voice_fan_pct;
```

#### 璧疯浆 + 鏂滃潯

```c
if (fan_applied == 0 && target > 0) {
    kick_until = now + 300ms;
    fan_applied = 100;
}

if (kick_until 鏈埌)
    fan_applied = 100;
else
    fan_applied 姣忔 +4 鎴?-4锛岀洿鍒?target;
```

鐩殑锛?
- 鍐插嚮锛氬厠鏈嶅皬椋庢墖闈欐懇鎿︼紱
- 鏂滃潯锛氶伩鍏嶇數娴佸啿鍑汇€佸櫔闊冲拰鏈烘搴斿姏銆?
### 4.7 UI `ui.c`

鍥涢〉锛?
| 椤?| 缁樺埗鍑芥暟 | 鍐呭 |
|---|---|---|
| P0 | `draw_main()` | 鍦烘櫙銆佹俯搴︺€佹箍搴︺€侀棬銆佺伅銆侀鎵囥€佽繘搴︽潯 |
| P1 | `draw_env()` | AHT/鍏夌収/闂ㄧ/閾捐矾甯ф暟 |
| P2 | `draw_act()` | 闂ㄥ紑鏃堕暱銆佷笅鍙?vs 瀹為檯銆丄CT 鐘舵€?|
| P3 | `draw_sys()` | A/B 閾捐矾銆丆RC銆佹孩鍑恒€佽繍琛屾椂闂?|

缁樺埗娴佺▼锛?
```c
ui_tick():
  姣?100ms:
    anim_tick();
    濡傛灉 voice_ui_mode 鏈夋晥 -> draw_voice()
    鍚﹀垯 oled_clear(); 鎸?page 鐢诲搴旈〉闈?
    print_csv() 姣?1s
```

`ui_flush_step()` 璋?`oled_flush_step()`锛屾瘡娆″彧鍙戜竴椤碉紝閬垮厤 UI 鍗′綇閫氫俊銆?
璇煶鍏ㄥ睆锛?
- `ui_voice_listening()`锛歚VOICE / LISTENING...`锛? 绉掕秴鏃讹紱
- `ui_voice_action()`锛歚VOICE / LIGHT ON` 绛夛紝1.8 绉掕秴鏃讹紱
- 鐐规牴鎹?`now/250ms` 鍔ㄦ€佸彉鍖栵紱
- 鍏ㄥ睆瑕嗙洊鏅€氶〉闈€?
鏍囬鏍忥細

```c
page_title(title, right, page)
```

- 鍏堝～鐧?128脳12锛?- 鏍囬鍙嶇櫧锛?- 鍙充晶椤电爜 `1/4`锛?- 鍙充晶鍦烘櫙鍚嶏紙濡傛灉绌洪棿澶燂級銆?
### 4.8 璇煶 `voice.c`

- SCI2锛歅302 TX / P301 RX锛?- 115200锛?N1锛?- 涓柇鍐?64 瀛楄妭鐜舰缂撳啿锛?- `voice_poll()` 涓诲惊鐜В鏋愶細
  - 鍗曞瓧鑺?0x01~0x08锛?  - 鎴?ASCII 琛岋細`LIGHT_ON\n` 绛夛紱
  - 鍚屼竴鍛戒护 400ms 鍐呭彧璁や竴娆°€?
鍛戒护鏄犲皠锛?
```text
08 鍞ら啋 -> ui_voice_listening
01 寮€鐏?-> control_voice_light(true)
02 鍏崇伅 -> control_voice_light(false)
03 鐑?  -> fan_step(+20)
04 鍐?  -> fan_step(-20)
05 寮€椋庢墖 -> fan(100)
06 鍏抽鎵?-> fan(0)
07 閫€涓?-> 鍙洖璇?+ 鍒锋柊宸叉湁浼樺厛
```

`host_voice_cmd()` 姣忔鍏?`control_voice_refresh()`锛屾妸宸叉湁鐏厜/椋庢墖浼樺厛閲嶆柊璁℃椂 30 绉掋€?
### 4.9 CSV

`print_csv()` 姣忕浠庤皟璇曚覆鍙ｈ緭鍑猴細

```text
time,scene,door,temp,hum,lux,alarm,fan,light,act_fan,act_light,a_frames,b_frames,door_alarm
```

鐢ㄩ€旓細PC 澶у睆/Excel 璁板綍锛涗笉褰卞搷鎺у埗銆?
---

## 5. ENV v1.2

鏂囦欢锛歚02_婧愮爜/ENV/`

### 5.1 鍒濆鍖?
- `comm_open(LINK_A)`锛?- `node_ui_init(ROLE_ENV)`锛?- `aht20_init()`锛?- 闂ㄧ涓婄數鍏堣涓€娆★紝浣滀负鍒濆鐘舵€併€?
### 5.2 涓诲惊鐜妭鎷?
| 浠诲姟 | 鍛ㄦ湡 | 璇存槑 |
|---|---|---|
| 闂ㄧ閲囨牱 | 10ms | 鍙樺寲鍚?30ms 娑堟姈 |
| AHT20 | 2s | 绗竴娆＄珛鍗宠锛涜浆鎹㈢瓑寰?80ms |
| ADC/鍏夌収 | 250ms | 8 娆″钩鍧?+ 4 鐐规粦鍔ㄥ钩鍧?|
| 涓婃姤 ENV_DATA | 250ms | 9 瀛楄妭 |
| BOOT 韬唤 | 3s | 瑙掕壊/鐗堟湰 |
| OLED | 100ms | 鏈湴鐘舵€侀〉 |

### 5.3 AHT20

`aht20.c`锛?
1. 涓婄數绛?50ms锛?2. 鎺㈡祴 0x38锛?3. 杞浣?0xBA锛?4. 鏍″噯鍛戒护 `0xBE 0x08 0x00`锛?5. 璇荤姸鎬?bit3锛岀‘璁ゅ凡鏍″噯锛?6. 瑙﹀彂娴嬮噺 `0xAC 0x33 0x00`锛?7. 绛?80ms锛?8. 璇?6 瀛楄妭锛?9. 鍘熷鍊艰浆娓╁害/婀垮害锛?10. 涓€闃朵綆閫氾細鏂板€?1/4銆?
娓╁害鍏紡锛?
```c
t_x100 = raw_t * 20000 / 2^20 - 5000;
rh_x100 = raw_rh * 10000 / 2^20;
```

### 5.4 鍏夌収

`analog.c`锛?
- ADC 璇?8 娆″彇骞冲潎锛?- 鍐嶈繘 4 鐐规粦鍔ㄥ钩鍧囷紱
- LDR 鍦ㄤ笂銆?0k 鍦ㄤ笅锛岃秺浜數鍘嬭秺楂橈紱
- 鐩存帴鎸?`raw / 4095 * 100` 缁?0~100%銆?
### 5.5 NTC 鐨勫鐞?
浠ｇ爜閲屼繚鐣欎簡 NTC 鍏紡鍜?`analog_read()` 鐨?NTC 杈撳嚭锛屼絾 `env_run()` 閲屽己鍒讹細

```c
ntc_ok = false;
ntc_t = 0;
```

鍘熷洜锛氭渶缁堢‖浠跺凡鍘绘帀 NTC锛孭014 鎮┖鏃朵笉鑳借鍒ゆ垚鏈夋晥娓╁害銆?
### 5.6 涓婃姤

`MSG_ENV_DATA` 9 瀛楄妭锛?
- 娓╁害/婀垮害鐢?AHT20锛?- 鍏夌収鐢?LDR锛?- flags 鍙疆 `DOOR/AHT_OK/LDR_OK`锛?- `NTC_OK` 涓嶇疆浣嶃€?
闂ㄧ姸鎬佸彉鍖栧彟澶栧彂 `MSG_DOOR_EVT`锛岃 HOST 绔嬪嵆鍝嶅簲锛屼笉鐢ㄧ瓑 250ms銆?
---

## 6. ACT v1.2

鏂囦欢锛歚02_婧愮爜/ACT/`

### 6.1 鍒濆鍖?
- `hw_fan_set(0)`銆乣hw_light_set(false)`锛?- `comm_open(LINK_B)`锛?- `rtc_init()`锛?- `node_ui_init(ROLE_ACT)`銆?
### 6.2 鏀跺懡浠?
`MSG_ACT_CMD` 2 瀛楄妭锛?
```text
[0] 椋庢墖 0~100
[1] 鐏?0/1
```

澶勭悊锛?
- 椋庢墖闄愬箙 100锛?- 绔嬪嵆 `hw_fan_set` / `hw_light_set`锛?- 璁板綍 `t_cmd`锛屾竻 failsafe銆?
### 6.3 澶辨晥瀹夊叏

```c
if (have_cmd && now - t_cmd > 3000ms)
{
    failsafe = true;
    fan = 0;
    light = false;
    hw_fan_set(0);
    hw_light_set(false);
}
```

閾捐矾鏂簡 3 绉掞紝ACT 鑷繁鍏ㄥ叧锛屼笉渚濊禆 HOST銆?
### 6.4 鐘舵€佸洖鎶?
姣?500ms 鍙?`MSG_ACT_STATE`锛?
```text
[0] 瀹為檯 fan
[1] 瀹為檯 light
[2] flags锛歠ailsafe
```

HOST P2 椤电敤瀹冩樉绀衡€滀笅鍙?vs 瀹為檯鈥濄€?
### 6.5 RTC

`rtc.c` 鐩存帴鎿嶄綔 RA4M2 RTC 瀵勫瓨鍣細

- 鎵撳紑 MSTP RTC 鏃堕挓锛?- 鍚姩 32.768kHz 瀛愭椂閽燂紱
- 澶嶄綅 RTC锛?- `RCKSEL=0` 閫夊瓙鏃堕挓锛?- `HR24=1` 24 灏忔椂鍒讹紱
- BCD 鍐欐棩鏈?鏃堕棿锛?- `START=1`銆?
璁剧疆锛?
```c
rtc_set_datetime(yy,mo,dd,hh,mm,ss);
rtc_set_hms(hh,mm,ss);
```

璇诲彇锛?
```c
rtc_get_date(&yy,&mo,&dd);
rtc_get_hms(&hh,&mm,&ss);
```

娉ㄦ剰锛?
- 娌℃湁鐢垫睜澶囦唤锛屾柇鐢靛悗鏃堕棿鍙兘澶嶄綅锛?- 涓婄數榛樿 2026-01-01 00:00:00锛?- 閫氳繃璋冭瘯涓插彛 `T...` 鎴?`鍚屾鐢佃剳鏃堕棿.bat` 鏍″噯銆?
### 6.6 ACT OLED

`node_ui_act()`锛?
- 涓婂崐灞忔棩鏈?`20YY-MM-DD` 灏忓瓧锛?- 鏃堕棿 `HH:MM` 8脳16 鍔犵矖锛?- 鍙樉绀烘椂鍒嗭紝涓嶆樉绀虹锛?- 涓嬪崐灞忎袱椤碉紝4 绉掕疆鎾細
  - 绗?1 椤碉細FAN/LIGHT銆丆MD銆丷X锛?  - 绗?2 椤碉細LINK/AGE銆丗S/B F銆?
---

## 7. 鍏抽敭绠楁硶鎬荤粨

### 7.1 娓╁害 鈫?椋庢墖

```text
T 鈮?26鈩?      -> 0
26 < T < 32   -> (T-26)脳100/6锛屾暣鏁板悜涓嬪彇鏁?T 鈮?32鈩?      -> 100
```

### 7.2 鍦烘櫙鏄犲皠

```text
AUTO:  max(闂ㄥ紑?35:0, 娓╁害鐩爣)
HOME:  max(35, 娓╁害鐩爣)
NIGHT: clamp(娓╁害鐩爣,20,30)
AWAY:  0
```

### 7.3 鏈€浣庤繍琛?
```text
target > 0 涓?target < 30 涓?涓嶆槸 NIGHT -> 30
```

### 7.4 璇煶浼樺厛

```text
鍛戒护鍒拌揪 -> 璁剧疆 voice_*_active/until
鎺у埗灞?-> 鑷姩鍊肩畻瀹屽悗锛岀敤璇煶鍊艰鐩?30 绉掑埌鏈?-> 鍥炶嚜鍔?```

### 7.5 璧疯浆/鏂滃潯

```text
0 鈫?闈?: 鍏?100% 鍐?300ms
涔嬪悗姣?50ms 鏈€澶?卤4%锛岀洿鍒扮洰鏍?```

### 7.6 鎶ヨ

```text
娓╁害 鈮?3鈩?/ 婀垮害 鈮?0% / 闂ㄥ紑 鈮?0s -> 铚傞福鍣?```

---

## 8. 鎬庝箞缂栬瘧

### 8.1 鐢?e虏 studio

1. 瀵煎叆 `02_婧愮爜/HOST`锛堟垨 ENV/ACT锛夛紱
2. 纭 FSP 6.6.0锛?3. `BOARD_ROLE` 閫?0/1/2锛?4. Build锛?5. 鐢熸垚 `.srec`銆?
### 8.2 鎵嬪姩 GCC

`03_宸ュ叿/鑴氭湰/build.ps1` 鍙寜瑙掕壊缂栬瘧锛涙牳蹇冨弬鏁帮細

```text
-mcpu=cortex-m33 -mthumb -mfloat-abi=hard -mfpu=fpv5-sp-d16
-DBOARD_ROLE=0/1/2
```

娉ㄦ剰锛?
- `BOARD_ROLE` 鏀归敊浼氱儳鎴愬埆鐨勮鑹诧紱
- HOST 婧愮爜宸插寘鍚闊?UI锛孍NV/ACT 婧愮爜娌℃湁锛?- 涓嶈鍙敼 `BOARD_ROLE` 灏辨妸 HOST 褰?ENV/ACT 鐑э紝UI/璇煶/RTOS 璧勬簮涓嶅悓銆?
---

## 9. 璋冭瘯椤哄簭

1. 涓嶆帴纭欢锛屼笁鍧楁澘鍒嗗埆鐑э紝涓插彛鐪?`ROLE=0/1/2`銆乣ALL PASS`锛?2. 鍙帴 A 閾捐矾锛岀湅 `LINK A OK`锛?3. 鎺?AHT20锛岀湅 P1 娓╂箍搴︼紱
4. 鎺ュ厜鏁?闂ㄧ锛岀湅 P1 鍏夌収/闂紱
5. 鎺?B 閾捐矾锛岀湅 P2/P3锛?6. 鎺ラ鎵?鐏紝鐪?P2 涓嬪彂 vs 瀹為檯锛?7. 鎺?SU-03T锛岀湅 `[HOST] voice cmd 0x..`锛?8. 闂ㄥ紑 30 绉掞紝鍚渹楦ｅ櫒銆?
---

## 10. 甯歌闂瀵瑰簲鐨勪唬鐮佷綅缃?
| 鐜拌薄 | 鍏堢湅 |
|---|---|
| 涓插彛娌℃湁 `ROLE` | `board_init()` / 璋冭瘯涓插彛 |
| `LINK A/B --` | `comm_open()` / 寮曡剼 / 娉㈢壒鐜?|
| 閾捐矾鏈夊抚浣?CRC 閿?| `protocol.c` / `proto_crc8` |
| 娓╁害/婀垮害 `--` | `aht20_init/read` / 杞欢 I2C |
| 鍏夌収 `LUX---` | `hw_init` 鐨?`ScanCfg` / `analog_read` |
| 椋庢墖 0% 鍏ㄩ€?100% 鍋?| `hw_fan_set` 鐨勪綆鐢靛钩鍙嶇浉 |
| 鐏笉浜?| `hw_light_set` 楂樼數骞?/ P409 |
| OLED 涓嶅埛鏂?| `oled_clear` / `s_flush_page` |
| 璇煶娌″弽搴?| `voice_init` / P301/P302 / 妯″潡 08 |
| 鏃堕棿涓嶅 | `rtc_init/set` / 鏃犵數姹?|
| 闂ㄤ笉鎶ヨ | `DOOR_ALARM_MS` / `alarm_door` / 铚傞福鍣?|

---

## 11. 鏂囦欢绱㈠紩

### HOST 涓撳睘

| 鏂囦欢 | 浣滅敤 |
|---|---|
| `ui.c/h` | 鍥涢〉 UI銆乼oast銆佸叏灞忚闊?|
| `voice.c/h` | SCI2 璇煶鎺ユ敹/瑙ｆ瀽 |
| `app.h` | HOST 杩愯鐘舵€?|
| `control.c/h` | 鍦烘櫙銆侀鎵囥€佺伅銆佽闊充紭鍏?|

### ENV 涓撳睘

| 鏂囦欢 | 浣滅敤 |
|---|---|
| `aht20.c/h` | AHT20 鍒濆鍖?璇诲彇/婊ゆ尝 |
| `analog.c/h` | ADC 骞冲潎銆丯TC 鍏紡锛堟渶缁堢鐢級銆丩DR |
| `node_ui.c/h` | ENV 鏈湴鐘舵€侀〉 |

### ACT 涓撳睘

| 鏂囦欢 | 浣滅敤 |
|---|---|
| `rtc.c/h` | RTC 瀵勫瓨鍣ㄣ€丅CD銆佹棩鏈熸牎楠?|
| `node_ui.c/h` | ACT 鏃堕棿/鏃ユ湡/杞挱椤?|

### 鍏辩敤

| 鏂囦欢 | 浣滅敤 |
|---|---|
| `hal_entry.c` | 瑙掕壊鍒嗗彂 + 涓変釜涓诲惊鐜?|
| `board.c/h` | SysTick銆佽皟璇曚覆鍙ｃ€佹寜閿€佽渹楦ｅ櫒銆丩ED |
| `comm.c/h` | 閾捐矾銆佺幆褰㈢紦鍐层€佹敹鍙?|
| `protocol.c/h` | 甯ф牸寮忋€丆RC8銆佽В鏋愮姸鎬佹満 |
| `hw.c/h` | 寮曡剼銆丄DC銆丳WM銆佺伅/椋庢墖 |
| `soft_i2c.c/h` | 杞欢 I2C |
| `oled.c/h` | SSD1306 鏄惧瓨/瀛椾綋/鍒嗛〉鍒锋柊 |
| `oledfont.h` | 6脳12銆?脳16 鐐归樀 |
| `selftest.c/h` | 鍗忚/鎺у埗鑷 |
| `app_config.h` | 瑙掕壊銆佸湴鍧€銆佸懆鏈熴€侀槇鍊?|

---

## 12. 鐗堟湰鍙疯鏄?
浠ｇ爜閲岀殑 `FW_VERSION` 鍜屽睆骞曚笂鐨勭増鏈瓧绗︿覆鐩墠浠嶆槸 `v1.00`锛屽彂甯冩枃浠舵寜 **v1.8** 鍛藉悕銆? 
杩欐槸鏄剧ず瀛楃涓?瀹忔病鏈夎窡鐫€鏀癸紝涓嶅奖鍝嶅姛鑳斤紱濡傛灉绛旇京瑕佹眰瀹屽叏涓€鑷达紝鎶?`FW_VERSION` 鏀规垚 `0x0108`銆丳3 鐨?`"v1.00"` 鏀规垚 `"v1.8"` 鍗冲彲銆?
---

## 13. 涓€鍙ヨ瘽鎬荤粨

> **HOST 鐢?50ms 鎺у埗鍛ㄦ湡绠楀満鏅拰椋庢墖鐩爣锛岀敤 100ms UI 鍛ㄦ湡鍒嗛〉鍒?OLED锛岀敤 250ms 涓嬪彂/1s CSV 鍋氶棴鐜拰璁板綍锛汦NV 鐢?10/30ms 闂ㄧ娑堟姈銆?s AHT20銆?50ms ADC 涓婃姤锛汚CT 鏀跺埌鍛戒护绔嬪嵆鎵ц锛?s 鏃犲懡浠よ嚜鍔ㄥ叏鍏筹紝骞剁敤 RTC 鍋氭湰鍦版椂闂存樉绀恒€?*

