# TPSAimFix 0.8.0｜第三人称瞄准修正

## 安装与升级

目标运行时为 Windows x64《辐射 4》1.10.163（OG）、1.10.984（NG）、1.11.221 和 1.11.240（AE）。请安装与游戏版本匹配的 F4SE 和 Address Library for F4SE Plugins，菜单需要 MCM。四个版本均待实机验收。

退出游戏，用 MO2 安装名称含 CommonLibF4-OG-NG-AE 的测试版 ZIP，启用后通过 F4SE 启动。无需 ESP。升级时只保留一份生效的 TPSAimFix.dll，停用旧版 DevOverlay 和单独的英文菜单覆盖包。已有个人设置可以保留。源码见 https://github.com/Luguode-Rogue/TPSAimFix 。

## 0.8.0 测试版

合入 passed111 的多版本地址表和加载校验，沿用 0.7.3 的默认值与重置行为。反馈时请附游戏版本及 TPSAimFix.log。

## 0.7.3 更新

- 内置简体中文、英文和俄文 MCM 设置界面。首次使用或重置后，瞄准修正、落点副准星和重合显示开启，近距离上限为 5 米，弹道调试选项全部关闭。

## 0.7.2 更新

- 新增独立的圆形落点副准星，保留游戏主准星。可单独开启，无需打开调试弹道或瞄准修正。
- 加入未标记为瞬时命中的光束预览，扩大近挡检查和预测对大型杂物、场景道具等碰撞层的覆盖。具体效果取决于物体的碰撞模型。
- 三语菜单合并到同一个文件。打开 MCM → 第三人称瞄准修正，选择「设置」「Settings」或「Настройки」。三个页面共用同一套配置，退出暂停菜单后生效。

## 使用

默认开启瞄准修正。无遮挡时，3 米以内保留枪口起点，3 至 5 米平滑过渡，5 米起使用镜头线。近距离上限可调，近身遮挡检查范围独立。

副准星默认开启，腰射和瞄准时均可显示。圆环表示预计首次碰撞位置，近处受阻时加亮。默认与主准星重合时仍显示，可在「双准星设置」中关闭「重合时仍显示」。没有预测碰撞点或只能估算初始方向时不显示。

预测包含支持的弹道下落，不包含随机散布。多弹丸只显示中心预测。弹道调试分区的所有选项默认关闭。开启调试后，红线为原版，绿线为修正，实线为当前路径，虚线为对照。仅 MCM 菜单提供三语，调试文字仍为中文。

## English

Includes English, Simplified Chinese and Russian MCM settings. Install the CommonLibF4-OG-NG-AE ZIP with MO2. Test build for 1.10.163 / 1.10.984 / 1.11.221 / 1.11.240. Requires matching F4SE and Address Library, plus MCM for the menu. Disable older standalone translations. Open MCM → 第三人称瞄准修正 → Settings → Dual Reticle → Show Impact Reticle. By default the ring appears during hip fire and aiming, even when aligned with the crosshair. Close the pause menu to apply changes.

## Русский

Меню MCM доступно на русском, английском и упрощённом китайском. Установите архив CommonLibF4-OG-NG-AE через MO2. Тестовая версия для 1.10.163 / 1.10.984 / 1.11.221 / 1.11.240. Нужны соответствующие версии F4SE и Address Library, для меню — MCM. Отключите старые отдельные переводы. Откройте MCM → 第三人称瞄准修正 → Настройки → Дополнительный прицел → Показывать точку попадания. По умолчанию кольцо видно при стрельбе от бедра и при прицеливании, даже если оно совпадает с основным прицелом. Закройте меню паузы, чтобы применить изменения.

English MCM translation based on the contribution by Shadow0fTheWind.
