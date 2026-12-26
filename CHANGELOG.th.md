# M-Film มีอะไรใหม่

ฝั่งกล้อง ทีละเวอร์ชัน ไฟล์ของแต่ละเวอร์ชันอยู่ใน
[releases](https://github.com/HNGSeries/mfilm-canon-film-simulation/releases) ส่วน Darkrooms
มี[หน้าของตัวเอง](https://github.com/HNGSeries/Darkrooms-app/releases) [English](CHANGELOG.md)

## fork นี้: EOS 6D Mark II

M-Film 0.3.0 กับสิ่งที่เพิ่มเข้ามา เลขในวงเล็บด้านล่างเป็น issue และ pull request ของ M-Film เอง

- **Canon EOS 6D Mark II** (firmware 1.1.1) กล้อง DIGIC 7 ตัวแรกของ M-Film ลองบนกล้องจริงแล้วถึงขั้นล้างม้วนได้ แต่ firmware ของ Canon
  หยุดทำงานสามครั้งระหว่างล้างม้วน (`ASSERT 0`, `TimeCodeMaster.c:467`) ตอนนี้ห้องมืดพักนานขึ้น และบันทึกไว้ว่ากำลังทำอะไรอยู่
  ยังไม่ยืนยันว่าอาการหายแล้ว
- **ล้างแบบ push**: *Settings → Push process* +1 หรือ +2 stop ใช้ได้ทุกกล้อง
- **ฟิล์ม 89 แบบ**: สูตรของ [Fuji X Weekly](https://fujixweekly.com/) 5 แบบ film simulation ของ Fujifilm 3 แบบ และ Night Series
  2 แบบ (Nocturne 3200, Nighthawk 3200) ทุกแบบมีฉลากกลักของตัวเอง
- **ห้องมืดบนคอม** ใน `darkroom/` ล้างม้วนจากการ์ดบนคอมพิวเตอร์

## 0.3.0

Film OS 2: ชั้นฟิล์มและห้องมืดเร็วขึ้น มี 25 ภาษา และ EOS M ใช้ M-Film Core

- **M-Film Core บน EOS M** ([#284](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/284)) zip ของ EOS M เป็น Magic Lantern ที่ตัดเหลือแค่ส่วนที่ M-Film ใช้
  และฝัง Film OS ไว้ในตัว ไม่ต้องโหลดเป็นโมดูล เปิดกล้องแล้วเข้า M-Film เลย ไม่มีเมนู Magic Lantern
  บน EOS M ชั้นฟิล์มเร็วขึ้นจาก 13.5 เป็น 20-28 เฟรมต่อวินาที และล้างรูป Medium จาก 72-89 วินาทีต่อเฟรมเหลือ 48-50 วินาที
  กล้องรุ่นอื่นยังเป็น Magic Lantern เต็มเหมือนเดิม และได้ของใหม่ข้อที่เหลือ
- **ชั้นฟิล์มวาดกลักแค่ครั้งเดียว** ([#284](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/284)) แล้วคัดลอกไปใช้ หมุนชั้นจึงใช้งานน้อยลงมาก กลักตรงกลางกลับมาใหญ่กว่ากลักข้าง ๆ
  ลองบน EOS M แบบ Core แล้ว ส่วนแบบโมดูลบนกล้องรุ่นอื่นยังไม่ได้ลอง
- **ล้างรูปเร็วขึ้น** ([#284](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/284)) สร้างเกรนสองรอบ และอ่าน RAW โดยไม่ต้อง seek ทุกช่วง การคัดลอกจากบัฟเฟอร์การ์ดของ Canon
  ทำทีละ word แทนทีละ byte บน EOS M จากเดิม 6 ถึง 8.5 วินาทีต่อเฟรม เหลือ 1.5 วินาที
- **25 ภาษา** ([#284](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/284)) *Settings → Language* ตามภาษาเมนูของ EOS M รวมไทย จีน ญี่ปุ่น เกาหลี รัสเซีย อาหรับ
  และคำอธิบายฟิล์มทุกตัว *Auto* ยังแสดงภาษาอังกฤษไปก่อน คำในช่องมองภาพยังเป็นภาษาอังกฤษ คำแปลยังไม่ได้ให้เจ้าของภาษาตรวจ
  ลองบน EOS M แล้วทุกภาษาจนถึงจีนตัวย่อ ส่วนจีนตัวเต็ม เกาหลี ญี่ปุ่น ยังไม่ได้ลอง
- **ฟิล์มครบ 79 ตัว** ทุกกล้อง รวม Core ([#288](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/288)) ลองบน EOS M แล้ว
- **กรอฟิล์มจากหน้า Darkroom** ([#284](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/284)) กด SET ที่ม้วนที่อยู่ในกล้อง จะถามว่าจะกรอไหม แล้วม้วนนั้นรอล้างในรายการ ลองบน EOS M แล้ว
- **EOS M: กด DOWN ค้างเพื่อติดดาวฟิล์ม** ([#284](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/284)) EOS M ไม่มีปุ่ม TRASH ตอนอยู่ใน Film OS ยังไม่ได้ลองบนกล้อง
- **Settings → Flash** ([#284](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/284)) เปิดปิดการยิงแฟลชของ Canon บนกล้องที่ทำได้ ยังไม่ได้ลองบนกล้อง
- **ช่องมองภาพแบบ Classic** ([#284](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/284)) เอาแถบด้านขวาออก เหลือแถบเดียวใต้ภาพ ยังไม่ได้ลองบนกล้อง
- **ลิงก์ไป mfilm.app** ([#284](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/284)) ในบรรทัดของห้องมืดและ README บนการ์ด

ตารางสียังเป็นของ 0.2.6 ม้วนที่ล้างออกมาสีเหมือน 0.2.8

## 0.2.8

ชั้นฟิล์มเร็วขึ้น และแก้บั๊ก 3 เรื่องจากที่ผู้ใช้รายงาน ไม่มีปุ่มหรือเมนูใหม่ หน้าตาชั้นฟิล์ม ฉลากกลัก และรูปที่ล้างออกมาเหมือนเดิม

- **เปลี่ยนชั้นและใส่ฟิล์มเริ่มเร็วขึ้น** ([#265](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/265)) พื้นหลังของชั้นถูกเก็บไว้ ไม่ต้องวาดใหม่ทุกครั้ง
  ฉลากกลักวาดตอนที่กลักโผล่ขึ้นจอ ส่วนกลักถัดไปวาดล่วงหน้าตอนชั้นหยุดนิ่ง เฟรมแรกของชั้นใหม่ใช้งานเหลือราวหนึ่งในสาม
  (15.3 ล้านคำสั่ง เหลือ 4.7 ล้าน นับบนตัวจำลองที่ build สำหรับชิปของกล้อง) ตอนใส่ฟิล์มก็เช่นกัน (13.6 ล้าน เหลือ 4.6 ล้าน)
- **กล้องที่ช้าหมุนชั้นได้ลื่นขึ้น** ([#271](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/271)) log จาก EOS M บอกว่าชั้นฟิล์มวิ่ง 13 เฟรมต่อวินาที
  ทั้งที่ลดรายละเอียดกลักจนต่ำสุดแล้ว จึงแก้สองอย่างสำหรับกล้องแบบนี้ เฟรมที่ช้าอยู่แล้วไม่ต้องรออีก 10 ms ก่อนเฟรมถัดไป
  และตอนชั้นกำลังหมุน กลักจะวาดครึ่งความกว้าง (วาดคอลัมน์เว้นคอลัมน์แล้วแสดงซ้ำ) พอหยุดก็กลับมาคมเท่าเดิม
  กล้องที่วาดทันจะวาดเต็มตลอดเหมือนเดิม บนตัวจำลอง เฟรมตอนหมุนใช้งานน้อยลง 27% คาดว่า EOS M จะได้ราว 19 ถึง 20
  เฟรมต่อวินาที ตัวเลขนี้ยังไม่ได้วัดบนกล้องจริง
- **Debug log บอกเรื่องชั้นฟิล์มมากขึ้น** ([#271](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/271)) มีเวลาที่ใช้วาดฉลาก (`+ N label paint`
  และบรรทัด `N labels painted in N ms`) กับจำนวนเฟรมที่วาดแบบเร็ว (`quality N, N coarse`)
  และเมื่อเข้าชั้นฟิล์มซ้ำ ฉลากแต่ละอันวาดครั้งเดียว ไม่ใช่สองครั้ง
- **ล้างฟิล์มค้างเพราะแบตหมด กลับมาล้างต่อได้** ([#266](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/266)) ถ้าไฟดับตอนกำลังล้าง
  จะมีไฟล์รูป contact sheet หรือ JPEG ค้างอยู่บนการ์ดแบบไม่ครบ แต่ Darkroom นับว่าม้วนนั้นล้างเสร็จแล้ว
  ตอนนี้ Darkroom ตรวจว่าไฟล์ครบจริง เขียนลง log ว่าเฟรมไหนไม่ครบ แล้วล้างเฟรมนั้นใหม่
  ผู้รายงานลองบน EOS M แล้ว ม้วนล้างต่อได้หลังถูกขัดจังหวะ
- **เฟรมที่หยุดกลางคัน ไม่ทิ้ง JPEG ที่ดูเหมือนเสร็จ** ([#270](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/270)) ถ้าหยุดล้างกลางรูปขนาด Medium หรือ Large
  (กด MENU หรือกล้องดับ) ไฟล์ JPEG ถูกปิดท้ายเหมือนรูปครบ ทั้งที่มีแค่แถวบนๆ ตอนนี้ไฟล์แบบนั้นจะถูกลบ
  และเฟรมยังรอล้างอยู่ การ์ดที่ 0.2.7 ทิ้งไฟล์แบบนี้ไว้ เฟรมเหล่านั้นจะถูกล้างใหม่
  ม้วนที่ไม่มี contact sheet จะเปิดหน้า Prints ที่รูปแรก ไม่ใช่หน้าดำ ยังไม่ได้ลองบนกล้อง
- **Settings > Manual lens กด SET วนผ่าน f/22 ได้** ([#269](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/269)) เดิมกด SET ไล่ Aperture และ
  Widest aperture ขึ้นไปถึง f/22 แล้วค้าง ตอนนี้กดต่อจะวนกลับไปค่ากว้างสุด ใช้ SET ปุ่มเดียวไปได้ทุกค่า
  ส่วน Left และ Right ยังหยุดที่ปลายเหมือนเดิม ยังไม่ได้ลองบนกล้อง

ตารางสียังเป็นของ 0.2.6 รูปที่ล้างออกมาเหมือน 0.2.7

## 0.2.7

- **ล้างม้วนเดิมใหม่ได้** ([#262](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/262)) ในหน้า Darkroom เลือกม้วนที่ล้างแล้ว กด RIGHT กล้องจะถาม
  "Develop roll 008 again?" กด SET เพื่อลบรูปเดิมแล้วล้างใหม่จาก RAW ด้วย Date stamp ขนาดรูป และค่าที่ตั้งอยู่ตอนนี้
  เช่น เปิด Date stamp ทีหลัง ม้วนที่ล้างใหม่ก็จะมีวันที่
- **Settings > Film ISO** ([#262](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/262)) **Free** (เหมือนเดิม) ใส่ฟิล์มแล้วกล้องตั้ง ISO ตามฟิล์ม
  หลังจากนั้นหมุนเปลี่ยนได้ **Locked** ล็อก ISO ไว้ตลอดที่ฟิล์มยังอยู่ในกล้อง ถ้าหมุนเปลี่ยน อีกหนึ่งวินาทีกล้องจะตั้งกลับ
  และขึ้นข้อความ "ISO locked to the film: 400" ยังไม่ได้ลองบนกล้อง
- **ตัวพิมพ์วันที่เป็นสีขาวบนฟิล์มขาวดำ** ([#262](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/262)) ฟิล์มสียังเป็นสีส้มเหมือนเดิม
- **หน้า Support มีบัญชีของ M-Film** ([#262](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/262)) ใต้ QR ได้แก่ Instagram และ Threads @mfilm.official
  และ X @mfilm_official แก้ได้ที่ `ml-dev/donate.txt` (`follow ชื่อ @handle`)

ตารางสียังเป็นของ 0.2.6 ที่เปลี่ยนมีแค่ตัวพิมพ์วันที่บนฟิล์มขาวดำ

## 0.2.6

- **ฟิล์ม 9 ตัวใช้สีจาก spektrafilm ที่ค่าแสงของ spektrafilm เอง** ([#260](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/260)) ได้แก่ Portra 160,
  400 และ 800, Ektar 100, Gold 200, Pro 400H, Velvia 100, Provia 100F และ Kodachrome 64 ใน 0.2.5 ตารางสีของฟิล์มพวกนี้
  ก็มาจาก spektrafilm แต่ตั้งให้สว่างเท่าลุคเดิมที่มาแทน ซึ่งสว่างกว่าที่ spektrafilm วัดแสงไว้ 0.3 ถึง 0.9 สต็อป
  สีจึงไม่เหมือน spektrafilm ตอนนี้ฟิล์มเนกาทีฟต่างจากภาพของ spektrafilm เองจากเฟรมเดียวกันแค่ราว 1.6 dE
- **ฟิล์มใหม่อีก 11 ตัว จาก spektrafilm** (ชั้นฟิล์มจาก 68 เป็น 79, [#260](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/260)) ได้แก่ Kodak Portra 800
  แบบ push 1 และ 2 สต็อป (EI 1600 และ 3200), UltraMax 400, Ektachrome E100, Vision3 50D, 200T, 250D และ 500T,
  Verita 200D และ Fujifilm C200 กับ X-TRA 400 ส่วน Vision3 และ Verita เป็นฟิล์มเนกาทีฟภาพยนตร์ (ECN-2) อยู่บนชั้น cine
- **แสงฟุ้งรอบจุดสว่าง (halation) เหลือแค่จางๆ ทุกตัว** คือ 0.01 จากเดิมใน 0.2.5 ที่ 0.15 ถึง 0.4 ซึ่งฟุ้งมากไป
  ([#260](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/260)) จุดที่เริ่มฟุ้งและสีของแสงฟุ้งยังเหมือนเดิม
- **FAVORITES บนชั้นฟิล์ม** ([#258](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/258)) กด TRASH บนชั้นฟิล์มเพื่อติดดาวได้ถึง 5 ฟิล์ม (1100D ใช้ AV
  จอสัมผัสใช้สองนิ้วแตะ) ฟิล์มที่ติดดาวจะอยู่ในแท็บของตัวเองเหนือ RECENT ตามลำดับที่ติดดาว และถ้าฟิล์มในกล้อง
  ติดดาวไว้ ชั้นฟิล์มจะเปิดที่แท็บนี้ เดิม TRASH บนชั้นฟิล์มคือกลับหน้าแรก ตอนนี้ใช้ MENU แทน ยังไม่ได้ลองบนกล้อง
- **กลักฟิล์มทุกตัวมีฉลากของฟิล์มนั้นจริงๆ** ([#259](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/259)) ใช้ฉลากที่วาดให้ M-Film for Sony
  จากรูปกลักจริง แปลงเป็นสีของ film OS (`ML/DATA/FOSCANS.BIN`) ส่วนฟิล์มใหม่ 11 ตัววาดตามฉลากที่กล้องเคยวาดให้
  การ์ดที่ไม่มีไฟล์นี้จะใช้ฉลากที่กล้องวาดเองเหมือนเดิม ยังไม่ได้ลองบนกล้อง ต้องดูว่าชั้นฟิล์มเลื่อนเร็วแค่ไหน
  ตอนอ่านฉลากจากการ์ด
- **แผ่นเกรนกว้างเท่ารูป** ([#236](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/236) โดย @cedric-r) บนกล้องจริง แผ่นเกรนของ 0.2.5 ใหญ่เกินหน่วยความจำ
  ที่กล้องเหลืออยู่ กล้องจึงวาดเกรนแบบช้าแทน และบนผนังเรียบๆ ลายเกรนอาจซ้ำทุก 256 พิกเซล ตอนนี้แผ่นเกรนใส่ได้แล้ว
  และเกรนไม่ซ้ำกันตลอดความกว้างของรูป

รูปจะไม่ตรงกับที่ 0.2.5 เคยล้าง เพราะสี ความสว่าง และแสงฟุ้งของทุกฟิล์มเปลี่ยน
[Darkrooms](https://github.com/HNGSeries/Darkrooms-app/releases) เวอร์ชันถัดไปจะใช้ตารางสีของ 0.2.6

## 0.2.5

- **ชื่อ zip บอกรุ่นกล้อง เฟิร์มแวร์ และเวอร์ชัน** เช่น `mfilm-eosm-202-0.2.5.zip` สำหรับ EOS M บน firmware 2.0.2
  ส่วนกล้องที่ยังไม่มีคนลอง หรือลองแล้วยังมีปัญหา มี `_BETA` ต่อท้าย (`mfilm-eosm2-103-0.2.5_BETA.zip`)
  และตารางสีอย่างเดียวอยู่ใน `mfilm-0.2.5-tables.zip` ส่วนชื่อแบบ 0.2.4 คือ `M-Film-0.2.4-camera-EOSM.202.zip`
  ให้เลือกตัวที่มีรุ่นกล้องและ firmware ของคุณในชื่อ
- **เพิ่ม [Canon EOS M2](TESTING.md#canon-eos-m2)** (firmware 1.0.3) ให้ผู้ทดสอบลอง ([#181](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/181))
  ใช้พอร์ต Magic Lantern สำหรับ M2 ที่คนในชุมชน Magic Lantern ทำ และยังไม่มีใครลองกับ M-Film ใน zip ไม่มี
  `ML-SETUP.FIR` ตอนนี้จึงใช้ได้กับ M2 ที่เปิด Magic Lantern จากการ์ดได้อยู่แล้ว อย่าฟอร์แมตการ์ดนั้น
  และคง firmware ของ Canon ไว้ที่ 1.0.3 อย่าอัปเดตเป็น 1.0.4 ([#189](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/189), [#194](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/194))
- **เพิ่ม Canon EOS 1200D / Rebel T5 / Kiss X70** (firmware 1.0.2) ให้ผู้ทดสอบลอง ([#235](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/235))
  ใช้พอร์ต 1200D ของ Magic Lantern ที่ยังไม่อยู่ใน Magic Lantern เอง เปิดเข้า film OS ได้แล้วบน 1200D
  ของผู้ทดสอบ ([#187](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/187)) แต่ยังไม่มีใครลองถ่ายและล้างม้วนบนรุ่นนี้
- **กล้องวาดเกรนแบบเดียวกับ Darkrooms** ([#188](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/188), [#206](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/206);
  [#186](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/186), [#104](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/104)) ฟิล์มแต่ละตัวมีขนาดเม็ดเกรนของตัวเอง (ฟิล์ม 3200
  ไม่ออกมาละเอียดเท่าฟิล์ม 100 อีก) และแรงเท่าที่ Darkrooms ใส่ รูปขนาด Large ซึ่งเป็นขนาดที่วัดเทียบกันไว้
  ได้เกรนเท่ากับที่ Darkrooms ให้เฟรมเดียวกัน ส่วนรูป Medium และ Small ได้เกรนเท่าที่ความกว้างของรูปนั้นเห็นได้
  ยิ่งรูปเล็กยิ่งจางกว่า Large รูป Large และ Medium จึงมีเกรนแรงกว่าของ 0.2.4 และรูปจะไม่ตรงกับที่ 0.2.4 เคยล้าง
- **เกรนวาดครั้งเดียวต่อ film stock** เป็นแผ่นที่รูปอ่านไปใช้ ([#197](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/197)) บน 6D รูป Medium และ Large
  ใช้เวลาล้างนานกว่า 0.2.4 ราวหนึ่งในสี่ต่อเฟรม (Large จาก 44 เป็น 55 วินาที) ส่วน Small เท่าเดิม
  กล้องที่มีหน่วยความจำไม่พอ 2 MB สำหรับแผ่นนี้จะวาดเกรนทีละจุดแทน ได้เกรนเหมือนกันแต่ช้ากว่า
- **ชั้นฟิล์มเปิดตรงฟิล์มที่อยู่ในกล้อง** ([#237](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/237), [#241](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/241)) เดิมถ้ากรอฟิล์ม
  หรือใส่ม้วนด้วยวิธีอื่น ชั้นฟิล์มอาจเปิดตรง film stock ตัวก่อนหน้าและเลือกตัวนั้นไว้
- **สลับหมวดบนชั้นฟิล์มแล้วไม่มีหัวกระป๋องฟิล์มค้างบนจอ** เหนือชื่อหมวดอีก ([#229](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/229);
  [#183](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/183))
- **ห้องมืดหาเฟรมที่ Canon บันทึกลงโฟลเดอร์อื่นที่เลขเดียวกันเจอ** ([#222](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/222);
  [#220](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/220)) ถ้าการ์ดมีโฟลเดอร์ DCIM ของอุปกรณ์อื่นอยู่ก่อน (`100DMCR6`) Canon จะถ่ายลงโฟลเดอร์นั้น
  และ 0.2.4 ล้างม้วนนั้นออกมาเป็น "0 prints" ยังไม่ได้ลองบนกล้อง
- **ห้องมืดบอกชื่อ RAW ที่หายไปบนหน้าจอ** ([#244](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/244)) บน 600D หน้าจอขึ้น ".*s"
  แทนที่จะขึ้น "IMG_xxxx.CR2 isn't on the card" ชื่อฟิล์มที่ออกจากชั้นไปแล้ว และเฟรมที่ถ่ายเป็น JPEG ก็ขึ้นชื่อถูกแล้วเช่นกัน
- **50D: HUD ในช่องมองขึ้นใน LiveView เมื่อเปิด *Movie display*** ในเมนูของ Canon ([#221](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/221);
  [#211](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/211)) ยังไม่ได้ลองบนกล้อง ถ้ามี 50D ลองแล้วแจ้งผลได้ว่าขึ้นไหม
- **film OS รอให้จอเปิดก่อนเข้าคุมจอ** ([#208](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/208)) บน 5D Mark II (2.1.2) ของผู้ทดสอบคนหนึ่ง
  film OS ของ 0.2.4 เปิดแล้วปิดทันทีโดยไม่ขึ้นจอ ขณะที่ 5D Mark II ของผู้ทดสอบอีกคนบน firmware เดียวกันเปิดได้
  ([#238](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/238)) ยังพิสูจน์ไม่ได้ว่าจอเป็นสาเหตุ และยังไม่มีกล้องตัวไหนลองการแก้นี้ ตอนนี้ log
  บอกด้วยว่า film OS ปิดไปเพราะอะไร
- **ไฟล์ RAW ที่เสียหายจะหยุดและบอกสาเหตุ** ([#198](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/198), [#199](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/199)) แทนที่ห้องมืดจะค้าง
  ไปตลอด แครช อ่านเกินขอบไฟล์ หรือเขียนเกินตารางของมัน ส่วนไฟล์ฟอนต์ที่เสียหายจะถูกปฏิเสธ แทนที่จะอ่านเกินขอบ
  ([#205](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/205))
- **รอไฟการ์ดก่อนถอดการ์ด** ([#217](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/217); [#212](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/212)) README ใน zip,
  [TESTING.md](TESTING.md#2-install) และหน้าวิธีติดตั้งบอกแล้วว่า ทุกครั้งที่จะถอดการ์ด ให้ปิดกล้อง เปิดฝาช่องการ์ด
  แล้วรอให้ไฟการ์ดกะพริบแล้วดับก่อน (หรือรอ 5 วินาที แม้ไฟไม่กะพริบ) ถ้าดึงออกเร็วกว่านั้น กล้องอาจค้างและกินแบต
  ถอดแบตออกแล้วใส่กลับก็เปิดได้
- **บอกที่โหลด Darkrooms** ([#196](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/196)) บันทึกของทุก release และ README ในทุก zip ของกล้อง
  บอกแล้วว่าโหลด **Darkrooms** (มีตัว S) โปรแกรมล้างบนคอม ได้ที่[หน้า release ของ Darkrooms](https://github.com/HNGSeries/Darkrooms-app/releases/latest)
- **EOS M2 มีขั้นตอนติดตั้งและถอดออกของตัวเอง** ([#204](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/204), [#210](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/210),
  [#218](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/218); [#190](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/190), [#191](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/191), [#193](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/193))
  ทั้งใน README ใน zip, TESTING.md และหน้าวิธีติดตั้งบน mfilm.app บน M2 อย่าฟอร์แมตการ์ด ถ้าจะเอา M-Film ออก
  ให้ลบ `autoexec.bin` กับโฟลเดอร์ `ML` การก๊อปไฟล์ที่เก็บไว้ตอนติดตั้งกลับลงไป จะได้ Magic Lantern ที่มีอยู่ก่อนลง
  M-Film กลับมา ไม่ใช่กล้องแบบของ Canon เดิม
- **README ใน zip ของ 1100D บอกว่าต้องถอย firmware** ([#210](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/210)) เหมือนที่ TESTING.md บอกอยู่แล้ว
  firmware ล่าสุดของ Canon สำหรับรุ่นนี้คือ 1.0.6 แต่ M-Film ต้องใช้ 1.0.5 ให้ลงตัวอัปเดต 1.0.5 ของ Canon กลับก่อน
- **EOS M6 อยู่ในรายการ *ยังไม่รองรับ*** ([#213](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/213); [#195](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/195)) เพราะ Magic Lantern
  ยังไม่มีพอร์ตสำหรับรุ่นนี้
- **ลอง 0.2.4 บนกล้องเพิ่ม** ([#224](https://github.com/HNGSeries/mfilm-canon-film-simulation/pull/224)) 5D Mark II ([#238](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/238)), 60D
  ([#220](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/220)), 500D ([#207](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/207)) และ 50D ([#211](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/211)) เปิด film OS
  แบบโมดูลได้ และ 70D ที่เคยมีปัญหา ตอนนี้ใช้ได้แล้ว ([#58](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/58)) ดูได้ใน[ตารางกล้อง](README.th.md#กล้องที่รองรับ)
- **[คำถามที่พบบ่อย](README.th.md#คำถามที่พบบ่อย-faq) ใน README ตอบเพิ่ม** ทำไมกดชัตเตอร์ไม่ลงบน EOS M
  ([#83](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/83)) การรอตอนเปิดฝาช่องการ์ด การถอนการติดตั้ง และห้องมืดในกล้องกับ Darkrooms ต่างกันอย่างไร
  ([#200](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/200)) และบอกด้วยว่าความนุ่ม (soften) มีเฉพาะใน Darkrooms ห้องมืดในกล้องไม่มีขั้นนี้
  ([#104](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/104))

EOS M2, 1200D และ 1300D ยังอยู่ในขั้นทดสอบ ส่วน 700D ยังมีปัญหาที่รู้อยู่ zip ของสี่รุ่นนี้จึงมี `_BETA` ต่อท้าย
**ก๊อปโฟลเดอร์ `ML` ทั้งโฟลเดอร์จาก zip ลงการ์ด** ไม่ใช่แค่ `autoexec.bin` เพราะตัว film OS คือ `ML/modules/filmos.mo`

## 0.2.4

- **ฟิล์ม 9 ตัวได้สีจาก [spektrafilm](https://github.com/andreavolpato/spektrafilm)** ของ Andrea Volpato
  ซึ่งสร้างฟิล์มแต่ละตัวจากข้อมูลของผู้ผลิตทีละชั้น แล้วล้าง อัด และสแกน: Kodak Portra 160, 400 และ 800, Ektar 100,
  Gold 200 และ Kodachrome 64 กับ Fujifilm Pro 400H, Velvia 100 และ Provia 100F แต่ละตัวสว่างเท่าเดิม
  แต่สีและคอนทราสต์เปลี่ยน รูปจากฟิล์ม 9 ตัวนี้จึงไม่ตรงกับที่ 0.2.3 เคยล้าง ([เทียบกันอย่างไร](docs/spektrafilm.md))
  บนชั้นยังมี 68 film stock เท่าเดิม และยังไม่มีตัวไหนวัดเทียบฟิล์มจริงแล้ว ตารางพวกนี้เป็น CC BY-SA 4.0
  ทุก zip มี `SPEKTRAFILM_LICENSE.txt` มาด้วย
- **เกรนละเอียดขึ้น** สำหรับ Portra 400, Pro 400H และ Portra 400 NC, VC และ UC ([#80](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/80))
- **1300D ไม่ค้างตอนเปิดเครื่องอีก** ([#85](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/85)) คนลองคนแรกเจอบั๊กและแก้เอง เมื่อแก้แล้ว
  ชั้นฟิล์ม การถ่าย และห้องมืดในกล้องใช้ได้หมดบนกล้องของเขา zip ของรุ่นนี้ไม่มี `ML-SETUP.FIR`
  (Magic Lantern ไม่ได้ทำให้รุ่นนี้) ตอนนี้ zip มี **mlinstall** มาให้ในโฟลเดอร์ `mlinstall-for-your-computer`
  ใช้ตั้งกล้องจากคอมแทน (โฟลเดอร์นี้ไม่ต้องก๊อปลงการ์ด) และ M-FILM-README.txt ใน zip บอกวิธีไว้
- ชื่อ zip ทุกตัวบอกว่าเป็น M-Film เวอร์ชันไหน เช่น `M-Film-0.2.4-camera-EOSM.202.zip`

**ก๊อปโฟลเดอร์ `ML` ทั้งโฟลเดอร์จาก zip ลงการ์ด** อีกครั้ง เพราะตารางสีใหม่ 9 ตัวอยู่ใน `ML/DARKROOM`

## 0.2.3

0.2.3 เป็นเรื่องสี สำหรับทุกรุ่น:

- ม้วนเดียวกันได้สีเดียวกันทั้งล้างในกล้องและล้างด้วย **Darkrooms 0.2.0**: ทั้งสองล้างด้วยขั้นตอนเดียวกันและอ่านตารางสีชุดเดียวกัน
  ([#132](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/132); [ห้องมืดล้างอย่างไร](ml-dev/DEVELOPING.md)) ตั้งแต่เวอร์ชันนี้ Darkrooms อัปเดตตัวเองได้
- ห้องมืดล้างด้วย white balance ที่กล้องตั้งไว้ตอนถ่าย และตัดแสงตรงจุดที่รูปนั้นอิ่มตัวจริง ไฮไลต์ที่ขาวจ้าจึงไม่ติดชมพูอีก
- ฟิล์ม 59 ตัวที่สีมาจากตารางของ Pat David ได้รับโทนของภาพถ่ายสำเร็จตามที่ตารางพวกนั้นต้องการ
  ฟิล์มสีทุกตัวจึงเปลี่ยน และรูปจะไม่ตรงกับที่ 0.2.1 เคยล้าง
- แสงฟุ้งรอบไฮไลต์ (halation) เบาลงทุกฟิล์ม และไฮไลต์ไม่ติดแดงจากแสงของตัวมันเองอีก
- ฟิล์มพิมพ์ภาพยนตร์ 4 ตัวออกจากชั้น เหลือ 68 film stock
- ทุก film stock บอกว่าวัดเทียบฟิล์มจริงแล้ว หรือเป็นแค่ในสไตล์ของฟิล์มนั้น ([FILMS.md](FILMS.md))
  ตอนนี้ยังไม่มีตัวไหนวัดแล้ว: [วิธีถ่าย paired shot](docs/paired-shot.th.md)

**ก๊อปโฟลเดอร์ `ML` ทั้งโฟลเดอร์จาก zip ลงการ์ด** ไม่ใช่แค่ `autoexec.bin`: ตารางสีของฟิล์มเป็นไฟล์ใน `ML/DARKROOM` แล้ว
ถ้าไม่มี ห้องมืดจะหยุดและขึ้นว่า "no colour table"

## 0.2.1

เพิ่ม [Canon EOS 1300D](TESTING.md#canon-eos-1300d) ให้ผู้ทดสอบลอง รุ่นอื่นไม่มีอะไรเปลี่ยน ไม่ต้องอัปเดต

## 0.2: ทุกอย่างหลัง 0.1.6

- **รูปใหญ่ขึ้น** เลือก Small, Medium หรือ Large ก่อนเริ่มล้าง ใหญ่สุด 2592 × 1728 จากกล้อง 18 MP
- **ซูมได้** ตอนดูรูป หมุนวงล้อเพื่อซูมเข้า และกดลูกศรเพื่อเลื่อนดู
- **ช่องมอง 4 แบบ** Classic (แบบ SLR เดิม), Minimal, Rangefinder และ Clean ที่ *Settings → Viewfinder*
- **Home สั้นลง** สิ่งที่ต้องทำต่อไปอยู่บนสุด ตามด้วย Darkroom และ Settings มีแบตเตอรี่ทุกหน้า
- **ขนาดรูปและการซูม:** ดู [รูปที่ล้างได้ใหญ่แค่ไหน](README.th.md#รูปที่ล้างได้ใหญ่แค่ไหน)
- **หน้าล้างที่นิ่งขึ้น** ยังมีไฟแดง ถาดน้ำยา และกระดาษเหมือนเดิม แต่วาดจอใหม่เฉพาะตอนรูปเสร็จ
  CPU ตัวเดียวของกล้องจึงเอาไปล้างรูปแทนการเล่น animation กด INFO เพื่อหรี่จอระหว่างล้าง
- **White balance ของกล้อง** ห้องมืดล้างแต่ละรูปด้วย white balance ที่กล้องตั้งอยู่ตอนถ่าย การใส่ฟิล์มตั้งให้ตรงกับ
  แสงที่ฟิล์มนั้นทำมาให้ใช้: 5500 K หรือ 3200 K สำหรับฟิล์มทังสเตน ถ้าเปลี่ยนเอง รูปที่ล้างจะเปลี่ยนตาม
  รูปกลางวันจะเย็นกว่าเดิม เพราะค่าตายตัวเดิมอุ่นเกินไป
- **ฟิล์ม 59 ตัวที่สีมาจาก Film-Luts คอนทราสต์จัดขึ้นและเงามืดลง** ตารางสีของมันถูกทำด้วยตาบนรูปถ่ายที่เสร็จแล้ว
  แต่ห้องมืดป้อนรูปที่แบนกว่า JPEG จากกล้องให้ คือมีคอนทราสต์ราว 88 % ตอนนี้ป้อนโทนของรูปถ่ายที่เสร็จแล้ว
  (picture style Standard ของ Canon) โดยโทนกลางอยู่ที่เดิม ฟิล์มแปดตัวที่ใช้โมเดลของ M-Film เองไม่เปลี่ยน
- **ฟิล์มสี่ตัวออกจากชั้นแล้ว:** ฟิล์มพิมพ์ภาพยนตร์ Kodak Vision 2383, 2393 และ Fujifilm Eterna 3510, 3513
  ตารางสีของมันไม่มี license ระบุ ทำมาสำหรับภาพสแกนฟิล์ม ไม่ใช่ภาพถ่าย และไม่มีใครใส่ฟิล์มพิมพ์ในกล้องถ่ายรูป
  จึงเทียบกับของจริงไม่ได้ ม้วนที่ถ่ายด้วยฟิล์มพวกนี้ไปแล้วจะแสดงในห้องมืดด้วยชื่อของมัน และไม่ถูกล้างเป็นฟิล์มอื่น
  ไฟล์ RAW ยังอยู่บนการ์ด ถ้ามีม้วนของฟิล์มพวกนี้อยู่ในกล้องตอนอัปเดต ให้กรอฟิล์มก่อน
- **Date stamp** (*Settings → Date stamp*): วันที่ถ่ายสีส้มที่มุมรูป แบบกล้องคอมแพคที่มี data back
- **แบตเตอรี่** ข้างนาฬิกาทุกหน้าและในช่องมอง เป็นเปอร์เซ็นต์บน 60D, 6D, 70D, 5D Mark II และ 5D Mark III
  (แบตของรุ่นเหล่านี้รายงานค่าได้) รุ่นอื่นเป็นไอคอน 3 ระดับ เพราะ Canon รู้แค่นั้น
- **ฟิล์มที่ใส่ล่าสุด** มีชั้นของตัวเอง (RECENT) และชั้นวางเปิดที่ชั้นนี้ จะใส่ฟิล์มเดิมอีกม้วนก็กดครั้งเดียว
- **Settings** เหลือหน้าเดียว (ช่องมอง, exposure simulation, ขนาดรูป, date stamp, โหมดฟิล์ม)
  ที่เหลืออยู่ใน *Manual lens* และ *Advanced* ส่วน Wind lever ไม่ล็อกชัตเตอร์แล้ว: เตือนอย่างเดียว หรือปิด
- **เมนูเปลี่ยนหน้าทันที** เข้าและออกจากเมนูไม่มีการเลื่อนซ้าย-ขวาแล้ว เฟดระหว่างชั้นวาง ห้องมืด และ Prints สั้นลง
  และปิดได้ที่ *Advanced → Page fade*
- **ตัวเลขสว่างเมื่อหมุนปุ่ม** ไม่ใช่เฉพาะตอนกดชัตเตอร์ครึ่งทาง กล้องที่มีปุ่มหมุนสองตัว (50D, 60D, 70D,
  5D Mark II, 5D Mark III, 6D) ใช้ปุ่มบนเปลี่ยนชั้นบนชั้นวางฟิล์ม และปุ่มหลังเลือกฟิล์ม
- **EOS M: *Advanced → Hide Canon's graphics*** ไม่ให้สเกลชดเชยแสงและไอคอนของ Canon ทับช่องมอง
  (กรอบโฟกัสของ Canon หายไปด้วย จึงปิดไว้จนกว่าจะเปิดเอง)
- **build เดียว** ตั้งแต่รุ่นนี้ film OS โหลดเป็นโมดูลหลังกล้องเปิดบนทุกรุ่น Magic Lantern จึงใช้หน่วยความจำตอนเปิดเครื่อง
  เท่ากับตอนไม่มี M-Film ([เหตุผล](ml-dev/MEMORY.md)) สำหรับรุ่นที่เคย build รวมไว้จนถึง 0.1.6
  (EOS M, 6D, 5D Mark III, 60D, 500D, 50D, 5D Mark II) เรื่องนี้เป็นของใหม่: ดู [กล้องที่รองรับ](README.th.md#กล้องที่รองรับ)
