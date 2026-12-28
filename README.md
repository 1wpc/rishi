<p align="center"><img src="图片/头图.svg" alt="日蚀：AI 干活时，它安静陪着。需要你时，才亮起。" width="100%"></p>

<p align="center">
<img src="https://img.shields.io/badge/主控-ESP32--C6-e7352c?style=flat-square" alt="主控 ESP32-C6">
<img src="https://img.shields.io/badge/电脑端-macOS_13+-1d1d1f?style=flat-square" alt="macOS 13 以上">
<img src="https://img.shields.io/badge/已接入-Codex-4b7bec?style=flat-square" alt="已接入 Codex">
<img src="https://img.shields.io/badge/外壳-可_3D_打印-9aa2ad?style=flat-square" alt="外壳可 3D 打印">
<a href="LICENSE"><img src="https://img.shields.io/badge/授权-CC_BY--NC--SA_4.0-ffb866?style=flat-square" alt="CC BY-NC-SA 4.0"></a>
</p>

<p align="center">
<a href="#它怎么工作"><b>它怎么工作</b></a> ·
<a href="#自己做一台"><b>自己做一台</b></a> ·
<a href="#mac-软件"><b>Mac 软件</b></a> ·
<a href="#改成你自己的"><b>改成你自己的</b></a> ·
<a href="#授权"><b>授权</b></a>
</p>

<br>

AI 写代码的时候，你总得隔一会儿切回去看一眼：写完了没，是不是在等我点同意？

**日蚀把这件事搬到桌上。** 画面浮在一块玻璃棱镜里，背后是一圈灯，前面只有两颗机械键。**银键放行，红键叫停。**

## 它怎么工作

<table>
<tr>
<td width="46%"><img src="图片/一次任务.webp" alt="一次任务从思考到完成" width="100%"></td>
<td>

### 一次任务，就是一次日食

1. **思考、动手**：冰蓝色的光安静流动，几颗光点就是几个任务。
2. **需要你**：琥珀色亮起。左边红，右边绿，正好对着两颗键。
3. **按一下**：同意，它接着干。
4. **完成**：光绕满一圈，告诉你用了多久。

颜色说是什么事，动作说进行到哪，位置说该按哪颗键。

</td>
</tr>
</table>

### 工作时

<table>
<tr>
<td align="center" width="25%"><img src="图片/思考.webp" width="100%" alt="思考"><br><b>思考</b><br><sub>几团液体绕着转</sub></td>
<td align="center" width="25%"><img src="图片/动手.webp" width="100%" alt="同时跑三个任务"><br><b>多线并行</b><br><sub>三个任务，三颗光点</sub></td>
<td align="center" width="25%"><img src="图片/危险操作.webp" width="100%" alt="危险操作"><br><b>危险操作</b><br><sub>按住 1 秒才算同意</sub></td>
<td align="center" width="25%"><img src="图片/完成.webp" width="100%" alt="完成"><br><b>大功告成</b><br><sub>跑了十分钟以上才有</sub></td>
</tr>
</table>

### 休息时

<table>
<tr>
<td align="center" width="25%"><img src="图片/额度.webp" width="100%" alt="额度"><br><b>额度</b><br><sub>5 小时和本周剩余</sub></td>
<td align="center" width="25%"><img src="图片/番茄钟.webp" width="100%" alt="番茄钟"><br><b>番茄钟</b><br><sub>时长可以自己设</sub></td>
<td align="center" width="25%"><img src="图片/鱼缸.webp" width="100%" alt="鱼缸"><br><b>赛博鱼缸</b><br><sub>按红键喂食</sub></td>
<td align="center" width="25%"><img src="图片/追光.webp" width="100%" alt="追光"><br><b>追光</b><br><sub>光点碰到缺口就按</sub></td>
</tr>
</table>

<sub>动图由固件自己的绘图和灯效代码在电脑上生成，不是实拍。额度、文件名和时间是示例。</sub>

### 两颗键

| | 🔴 红键 | ⚪ 银键 |
|---|---|---|
| **AI 在等你** | 拒绝；按住 1 秒 = 拒绝并叫停 | 同意；危险操作要按住 1 秒 |
| **AI 在干活** | 按住 1 秒叫停 | 按住说话，触发你设好的语音输入 |
| **平时** | 当前页的动作 | 下一页 |

> [!IMPORTANT]
> **没人理，也绝不自动同意。** 等了 9 分半、拔线、退出或出错时，请求会交回 Codex 自己的弹窗。弹出后 0.8 秒内按键无效，免得你正要翻页就误批了。

## 自己做一台

<p align="center"><img src="图片/结构图.svg" alt="日蚀的结构：棱镜、键帽、机械轴、主控和屏幕、主体、灯罩、灯环、后盖、底盖" width="100%"></p>

<sub>结构图用较早的外壳版本渲染，打印时以 <code>外壳/v5/</code> 为准。</sub>

| 1 | 2 | 3 | 4 |
|---|---|---|---|
| **打印** | **接线** | **烧录** | **组装** |
| 三件外壳，切片文件显示约 6.5 小时 | 五个引脚：5V、GND、GP1、GP2、GP3 | 一条命令，再用两颗键校准方向 | 四颗螺丝，加一点 B7000 |

<p align="center"><img src="图片/接线图.svg" alt="接线图：灯环接 5V、GND、GP1，红键接 GP2，银键接 GP3" width="100%"></p>

**材料清单、每一步做法和常见问题：[搭建步骤 →](搭建步骤.md)**

## Mac 软件

<p align="center"><img src="图片/设置窗口.jpg" alt="日蚀设置窗口" width="88%"></p>

常驻菜单栏。选桌宠、排页面、改灯光、录语音快捷键，改完立刻生效，并存进日蚀里。

```bash
cd 电脑端/软件 && ./build.sh    # 生成 日蚀.app，需要 Xcode 命令行工具
```

第一次用要在 Codex 里信任日蚀的钩子，见[电脑端使用说明](电脑端/使用说明.md)。

```mermaid
flowchart LR
  A[Codex] -- 钩子事件 --> B[日蚀.app]
  B -- USB 串口 --> C[ESP32-C6]
  C --> D[棱镜画面]
  C --> E[灯环]
  F[红键 / 银键] --> C
  C -- 同意 / 拒绝 / 叫停 --> B
  B -- 答复 --> A
```

所有数据都走一根 USB 线。日蚀不读登录凭据，也不上传任何东西。

## 改成你自己的

| 想改什么 | 从这里开始 |
|---|---|
| 外壳 | [外壳设计说明](外壳/外壳设计说明.md)，STEP 可以导入大多数 CAD 软件 |
| 屏幕画面 | `固件/rishi/gfx.h` 和 `app.h`，命令见[固件说明](固件/固件说明.md) |
| 灯效 | `灯语/源文件/lamp.js`，用浏览器打开 `灯语/灯语预览.html` 看效果 |
| 设置窗口 | `设置窗口/源文件/page.html` |
| 接别的 AI 工具 | `电脑端/rishi.py` 和 `电脑端/hook.sh` |

不插板子也能测试：

```bash
python3 电脑端/测试.py          # 用假板子把整个流程走一遍
固件/源文件/demo.sh             # 用固件代码重新生成上面的动图，需要 pillow
```

<details>
<summary><b>文件夹说明</b></summary>

```text
外壳/        STL、STEP、切片工程、参数化源文件
固件/        ESP32-C6 程序（Arduino）
电脑端/      Mac 软件：窗口是 Swift，后台是 Python
设置窗口/    软件里设置页面的源文件
界面/ 灯语/  屏幕画面和灯效的源文件，编译设置窗口要用
图片/        说明文档的配图
```

</details>

## 现在的状态

这是样机阶段的项目，动手前先知道这些：

- [x] 样机的屏幕、灯环和 USB 通信能用
- [x] 真实的 Codex 任务状态、额度和按键同意
- [ ] 外壳 v5 整套打印验证（v4 打印并组装过，v5 改的是它暴露的问题）
- [ ] 实体红键叫停、语音松手自动发送的完整实测
- [ ] 软件公证（现在要自己编译）

> [!WARNING]
> **叫停不是立刻停。** Codex 会在下一次用工具时被拦下，正在跑的命令会跑完。不要当成安全急停用。

## 授权

除下面的第三方内容外，本仓库采用 [CC BY-NC-SA 4.0](LICENSE)：

| | |
|---|---|
| ✅ 可以 | 自己做、学习、修改和分享。注明出处，并附上本仓库链接 |
| ❌ 不可以 | 商用，包括售卖成品、套件、打印件，或放进收费产品。商用请先联系作者 |
| 🔁 必须 | 公开分享改过的版本时，用同样的协议。也请把修改后的源文件一起放出来 |

因为禁止商用，它不符合 OSI 对"开源软件"的定义，准确说是"源码公开、非商用"。

第三方内容：屏幕字形见[字体说明](字体说明.md)；屏幕初始化参数来自微雪的官方例程；编译固件要用的 Arduino ESP32 支持包有自己的授权，不包含在仓库里。

本项目和 OpenAI、微雪、Bambu Lab 没有关联，提到的名称归各自所有者。
