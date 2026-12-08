# -*- coding: utf-8 -*-
"""Offline lexical retrieval for the Memory Recall line protocol."""
import heapq
import json
import math
import re
import sys
import unicodedata
import zlib
from array import array
from collections import Counter, defaultdict
from datetime import date
from functools import lru_cache
from operator import mul


EN_SEARCH = {"scifact", "scidocs", "nfcorpus", "arguana"}
ZH_SEARCH = {"EcomRetrieval", "MedicalRetrieval", "VideoRetrieval", "DuRetrieval", "MMarcoRetrieval"}
HAN = re.compile(r"[\u3400-\u9fff]+")
WORD = re.compile(r"[a-z0-9]+")
LATIN_MARKS = str.maketrans({"α": " alpha ", "β": " beta ", "γ": " gamma ", "δ": " delta ",
                             "κ": " kappa ", "μ": " micro ", "’": "'", "‘": "'",
                             "–": "-", "—": "-", "×": "x", "é": "e", "ö": "o", "ü": "u"})
STOP = set("""a an the of to for with as from and or by on at in into but about is am are was
were be been being have has had having does do did doing will would should could can may might
must that which what who whom whose where when why how this these those there their they them
he him his she her hers i me my mine you your yours we us our it its then than any all both
some s t ll re ve d m don isn aren wasn weren if so also most much more very only""".split())
QUESTION_FILLER = set("""please remind recall remember previously mention mentioned tell told saying
said recently specific according conversation conversations wondering name many kind kinds
currently main really exactly narrator following question text story""".split())
IRREGULAR = {}


def aliases(words):
    parts = words.split()
    for word in parts:
        IRREGULAR[word] = parts[0]


for _line in """
child children kid kids
person people persons
woman women
man men
mouse mice murine
tooth teeth dental
foot feet
buy bought buying purchase purchased purchasing
take taken took taking
give gave given giving
go went gone going
get got gotten getting
run ran running runs
see saw seen seeing
say said saying
speak spoke spoken speaking
tell told telling
think thought thinking
feel felt feeling
teach taught teaching
learn learnt learned learning
write wrote written writing
read reading reads
make made making
find found finding
choose chose chosen choosing
recommend recommendation recommendations recommended recommending suggest suggests suggested suggestion suggestions
begin began begun beginning start started starting
end ended ending finish finished finishing
meet meeting met
lose lost losing
leave left leaving
win won winning
pay paid paying
send sent sending
hold held holding
become became becoming
grow grew grown growing
bring brought bringing
build built building
throw threw thrown throwing
eat ate eaten eating
drive drove driven driving
wear wore worn wearing
sleep slept sleeping
hear heard hearing
ride rode ridden riding
sell sold selling
plan planned planning plans
occur occurred occurring occurs
try tried tries trying
study studies studied studying
die died dying dies death
movie movies film films
photo photos photograph photographs picture pictures
book books novel novels
job jobs occupation occupations profession professions
father dad daddy
mother mom mum mommy
grandfather grandpa
grandmother grandma
husband hubby
color colour colours colors
favorite favourite favorites favourites
center centre centres centers
behavior behaviour behavioural behavioral
tumor tumour tumors tumours
cancer cancers carcinoma carcinomas
neuron neuronal neurons neurone neurones
inhibit inhibition inhibitory inhibits inhibited inhibiting
activate activation activated activates activating
regulate regulation regulatory regulates regulated regulating
express expression expressed expresses expressing
differentiate differentiation differentiates differentiated differentiating
proliferate proliferation proliferating proliferative
associate associated association associations associating
predict predicts predicting predicted prediction predictions predictive
protect protected protective protection
prevent preventive prevention prevented preventing
therapy therapies therapeutic therapeutics
treat treatment treatments treated treating
patient patients
diabetes diabetic diabetics
cardiac heart
renal kidney kidneys
hepatic liver
diet diets dietary
intake consumption consuming consume consumed
cellular cell cells
neural neural-network
optimize optimisation optimization optimisation optimizing optimised optimized
analyze analyse analysis analyses analyzing analysing analyzed analysed
classify classification classifying classified classifier classifiers
cluster clustering clusters clustered
recognize recognise recognition recognized recognising recognizing
retrieve retrieval retrieving retrieved
detect detection detecting detected
compute computation computing computational
evaluate evaluation evaluations evaluating evaluated
estimate estimation estimated estimating
model models modelling modeling modeled
algorithm algorithms algorithmic
use utilize utilise used using uses utilized utilizing
kilogram kilograms kg kgs
centimeter centimeters centimetre centimetres cm
pound pounds lbs lb
phone cellphone telephone smartphone phones
location located locations
height tall taller heights
weigh weight weighs weights weighed
attend attendees attendance attending attended attends
birth birthday birthdays born
correct correction corrected correcting
interest interested interests
update updated updating updates
""".strip().splitlines():
    aliases(_line)


@lru_cache(maxsize=90000)
def stem(w):
    v = IRREGULAR.get(w)
    if v is not None:
        return v
    if len(w) < 4 or w.isdigit():
        return w
    if w.endswith("ies") and len(w) > 4:
        w = w[:-3] + "y"
    elif w.endswith(("sses", "shes", "ches", "xes", "zzes")):
        w = w[:-2]
    elif w.endswith("s") and not w.endswith(("ss", "us", "is", "ous", "ics")):
        w = w[:-1]
    if len(w) > 5 and w.endswith("ing"):
        w = w[:-3]
    elif len(w) > 4 and w.endswith("ed"):
        w = w[:-2]
        if w.endswith("i"):
            w = w[:-1] + "y"
    if len(w) > 3 and w[-1] == w[-2] and w[-1] in "bdgmnpqrt":
        w = w[:-1]
    for end, repl in (("ization", "ize"), ("isation", "ize"), ("ational", "ate"),
                      ("fulness", "ful"), ("ousness", "ous"), ("iveness", "ive"),
                      ("tional", "tion"), ("ation", "ate"),
                      ("ically", "ic"), ("ical", "ic"),
                      ("ness", ""), ("ment", ""), ("ly", "")):
        if len(w) > len(end) + 3 and w.endswith(end):
            w = w[:-len(end)] + repl
            break
    if len(w) > 4 and w.endswith("e"):
        w = w[:-1]
    return w


# NFKC handles width and compatibility forms. Traditional character forms in
# titles and search strings also need a shared orthography.
for _pair in """無无 線线 數数 碼码 攝摄 影影 機机 電电 腦脑 話话 讀读 寫写 盤盘 鍵键 標标
螢萤 幕幕 顯显 示示 聲声 響响 樂乐 藍蓝 頻频 視视 聽听 錄录 像像 網网 頁页 軟软 體体
裝装 服服 購购 買买 賣卖 貨货 價价 錢钱 費费 優优 質质 產产 廠厂 專专 賣卖 營营
務务 實实 物物 風风 款款 輕轻 薄薄 時时 尚尚 飾饰 錶表 鞋鞋 褲裤 襪袜 內内 衣衣
複复 製制 門门 車车 輪轮 軸轴 輛辆 轉转 動动 開开 關关 啟启 鎖锁 蓋盖 燈灯
頭头 髮发 發发 臉脸 齒齿 牙牙 嘴嘴 臟脏 腸肠 胃胃 膽胆 膚肤 醫医 藥药 症症
療疗 養养 檢检 驗验 診诊 斷断 溫温 熱热 燒烧 痛痛 腫肿 癢痒 紅红 傷伤 傳传
染染 嚴严 較较 強强 輛辆 長长 壓压 處处 緊紧 鬆松 務务 點点 照照 顧顾
後后 裏里 裡里 這这 個个 們们 為为 麼么 問问 題题 應应 該该 過过 還还 對对
與与 當当 從从 來来 業业 國国 華华 臺台 灣湾 間间 層层 圖图 書书 學学 校校
師师 課课 練练 習习 說说 語语 認认 識识 見见 覺觉 變变 選选 擇择 方方 針针
種种 類类 樣样 別别 區区 獨独 雙双 幾几 萬万 億亿 萬万 歲岁 號号 場场 廣广
會会 議议 園园 館馆 遊游 戲戏 劇剧 畫画 動动 傑杰 龍龙 鳥鸟 魚鱼 貓猫 馬马
絲丝 綠绿 黃黄 銀银 銅铜 鋼钢 鐵铁 鋁铝 鑽钻 錦锦 綿绵 棟栋 寶宝 寧宁
縣县 鄉乡 損损 讓让 滿满 愛爱 難难 連连 結结 組组 導导 試试 筆笔 舊旧
歐欧 韓韩 補补 滅灭 滴滴 電电 源源 續续 級级 證证 據据 節节 韻韵 錯错 誤误
壽寿 兒儿 童童 婦妇 產产 餐餐 飲饮 輸输 測测 濾滤 滾滚 濃浓 細细 臨临
購购 規规 劃划 劑剂 劇剧 漢汉 準准 腎肾 臍脐 骯肮 舊旧 廚厨 牆墙 髒脏""".split():
    LATIN_MARKS[ord(_pair[0])] = _pair[1]


def normalize(s):
    return unicodedata.normalize("NFKC", s).lower().translate(LATIN_MARKS)


def english(s):
    return [stem(w) for w in WORD.findall(s) if w not in STOP]


def chinese(s):
    words = english(s)
    for run in HAN.findall(s):
        words.extend(run)
        words.extend(run[k:k + 2] for k in range(len(run) - 1))
    return words


FILLER = {stem(w) for w in QUESTION_FILLER}
RELATIONS = """
career occupation profession job employment work workplace
education academic university college school degree studies
family relative sibling brother sister parent mother father
child kid son daughter baby toddler children
spouse partner husband wife marriage married
holiday vacation trip travel visit tour journey destination
exercise workout gym fitness training physical activity
sport athlete team game competition tournament
home house apartment residence live housing
adopt adoption shelter rescue foster
religion religious faith belief god church spiritual
music concert band song musician musical instrument
art painting draw drawing artwork artist canvas
cook cooking recipe cuisine dish food meal
injury injure hurt accident pain
gift present giving
event festival convention conference gathering
employee staff colleague coworker team
price cost charge fee budget expensive money spending
time hour minute day schedule timetable
duration last long week weeks month months
capacity scale attendance attendee participants people
location place venue based held situated
update change switch replace transition shift previous instead originally now
enjoy like prefer preference favorite passion love interest hobby fond
job career software programming development coding developer
evidence research experiment study trial
raise increase elevate higher rise
decrease reduce decline lower reduction
heart cardiac cardiovascular coronary myocardial
stroke cerebrovascular vascular
blood hypertension hypertensive pressure
tumor cancer malignant neoplasm malignancy oncologic
obesity obese overweight adiposity
diabetes insulin glucose glycemic mellitus
pregnancy pregnant maternal prenatal
infant newborn baby neonatal
elderly senior older aging ageing
food diet nutrition dietary nutritional
plant vegetarian vegan meatless vegetables
fat lipid fatty cholesterol lipids
bone osteoporosis skeletal
sleep insomnia sleeping
brain cerebral neurological neuron
gut intestine intestinal bowel gastrointestinal
bacteria bacterial bacterium microbial microbiota
infection infectious pathogen disease
vitamin supplement supplementation dietary
allergy allergic hypersensitivity
antioxidant oxidative oxidation
chocolate cocoa cacao flavanol
protein peptide amino
folate folic folacin b9
cobalamin b12 cyanocobalamin
ascorbate ascorbic antioxidant vitamin
retinol carotene carotenoid vitamin
iron ferritin anemia anaemia deficiency
hypertension hypertensive antihypertensive
hyperlipidemia cholesterol triglycerides dyslipidemia
myocardial infarction coronary heart cardiovascular
breast mammary
lung pulmonary respiratory
skin dermatologic cutaneous
mouth oral dental
stomach gastric
colon colorectal colonic
alzheimer dementia cognitive cognition
inflammation inflammatory cytokine
arthritis osteoarthritis articular cartilage
stroke ischemia ischemic cerebrovascular
exercise aerobic activity fitness
pregnant pregnancy gestation maternal
infertility fertility reproductive
adolescent youth teenage teenager
longevity mortality lifespan survival
soy soya soybean isoflavone phytoestrogen
tea catechin polyphenol
fiber fibre bran wholegrain
salt sodium chloride
sugar sweetener sucrose fructose glucose
fish omega n3 epa dha fatty
alcohol ethanol drinking alcoholic
coffee caffeine caffeinated
carcinogen carcinogenic carcinogenesis
randomized randomised trial controlled placebo intervention
antibiotics antimicrobial antibacterial
immune immunity immunological
rodent rat mice mouse
flee fled escape run
afraid frighten fear terrified scared
anger angry furious rage
grief mourn sadness sorrow
remember recollect recall memory memories
reply respond answer
cry crying weep wept tear tears
look see observe notice gaze
benefit effect effects impact
learn learning training classification
image visual picture vision
document text information retrieval
network graph node link
method approach technique algorithm
model prediction inference
""".strip().splitlines()
EXPAND = defaultdict(set)
for _line in RELATIONS:
    _group = {stem(w) for w in _line.split()}
    for _word in _group:
        EXPAND[_word].update(_group - {_word})

ZH_RELATIONS = """
父亲 爸爸 老爸 我爸 父母 父辈
母亲 妈妈 老妈 我妈 父母
孩子 子女 小孩 儿子 女儿 儿童 宝宝
妻子 老婆 爱人 媳妇 夫人
丈夫 老公 配偶 爱人
祖父 爷爷 外公 祖辈
奶奶 姥姥 祖母 外婆
学校 校园 读书 上学 入学 教育 教学 班级
老师 教师 教授 导师 指导
工作 上班 职业 岗位 职位 公司 就职
同事 同僚 同仁 队友 员工
经费 费用 花费 成本 开销 开支 花销 预算 资金 钱
价格 价钱 报价 费用 收费
日期 哪天 几号 时间 什么时候
首次 第一次 起初 最初 开始 原先 原本 最早
如今 目前 现在 最新 最终 后来 最后
更换 换成 变更 修改 调整 改为 改成 取代
装修 装潢 施工 工程 翻新 改造
房屋 住房 房子 房产 住宅 公寓
支付 付款 收款 结算 转账
协议 合同 约定 条款
负责 管理 主管 主持 承担 分工
产品 项目 版本 研发 开发 上线 发布
旅行 旅游 出游 度假 行程
旅馆 酒店 宾馆 民宿 住宿
运动 锻炼 健身 体育 训练
爱好 兴趣 喜欢 热爱 偏好
乐器 音乐 演奏 乐队 曲子
图书 书籍 阅读 小说 书名
绘画 画画 美术 艺术 画作
电影 影片 影视 剧情 片子
摄影 照片 拍照 摄像 图片
亲人 家人 家庭 亲属
美食 食物 饮食 菜肴 做饭 烹饪
穿着 服装 衣服 穿搭 打扮
生病 疾病 患病 病症
药品 药物 用药 吃药 服药
医生 大夫 医师 医院 就诊
血压 高血压 降压
孩子 宝宝 婴儿 新生儿 小儿 幼儿
发烧 发热 体温 高热
怀孕 妊娠 孕妇 孕期 孕早期
月经 例假 经期 大姨妈
喂奶 哺乳 母乳 乳汁
贫血 血红蛋白 补血 缺铁
肿瘤 癌症 恶性 肿块
鼻炎 鼻塞 流涕 过敏
感冒 上呼吸道感染 着凉
头晕 眩晕 头昏
呕吐 恶心 反胃
腹泻 拉肚子 便稀
肚子 腹部 小腹
疼痛 酸痛 隐痛 疼
消炎 抗炎 抗感染
过敏 过敏原 变态反应
开刀 手术 切除 微创
疗程 治疗 医治 用药 服用
检查 化验 检测 诊断
能吃 可以吃 食用 饮食 忌口
水果 蔬菜 果蔬
恢复 康复 痊愈 自愈
影响 危害 副作用 不良反应
原因 病因 引起 导致 引发
预防 防止 避免 防范
长大 增高 身高 发育
手机 移动电话 智能机
电脑 笔记本 计算机
电视 电视剧 剧集 连续剧
动漫 动画 漫画 卡通
跳舞 舞蹈 舞步
女装 女士 女性 女款
男装 男士 男性 男款
冬季 冬天 冬款 保暖
夏季 夏天 夏款 防晒
儿童 小孩 孩子 童装
礼品 礼物 送礼
订制 定制 定做 订做
购买 买到 入手 选购
品牌 牌子 厂牌
安装 装配 安装方法
游戏 网游 手游 玩家
原理 机制 机理
方法 办法 方式 如何
后果 结果 结局 结尾 结束 最终
起因 成因 原因 因为 缘由
创造 建立 成立 创立 建设 建造 诞生
规矩 制度 规则 准则 秩序 规范
矛盾 反对 冲突 对立 争议
代价 牺牲 付出 损失
线索 秘密 真相 谜团 记忆
决定 决策 拍板 做主 确定
""".strip().splitlines()
ZH_GROUPS = [s.split() for s in ZH_RELATIONS]
ZH_FILL = re.compile(r"请问|请把|请说明|请指出|到底|这个|那个|怎样|怎么|什么|为什么|时候|哪些|一下|里面|一种|如何|具体|这件事|是怎样的")
PAST_ADVICE = re.compile(r"\b(?:you(?:'d| had| previously| once| originally| initially| first| recently| specifically| also| actually)* (?:recommend(?:ed|ations?)|suggested|gave|said|told|advised|proposed|provided|mentioned|shared|offered|listed|explained)|(?:did|had|have|were) you.{0,28}(?:recommend|suggest|give|say|advis|offer|provid|propos|list|mention)|your (?:original |previous |earlier )?(?:advice|suggestion|recommendation))\b")
SYNTHESIS = re.compile(r"you've (?:given|suggested|recommended|shared)|your (?:specific |earlier )?recommendations?|(?:summari[sz]e|compil[e]|consolidat[e]|synthesi[sz]e|combine|put together).{0,110}(?:we |we've |tips|strategies|advice|resources|recommendations)|(?:tips|strategies|recommendations|principles|resources|options) (?:that )?we(?:'ve| have)? discussed|(?:advice|tips) you")
PERSONAL = re.compile(r"\b(?:i (?:prefer|love|enjoy|like|need|can't|usually|always|recently|just|actually|want|hate|avoid)|my (?:favorite|own|new)|by the way|speaking of|reminds me|personally|i've (?:always|recently|been)|turns out)\b")
PAST_TIME = re.compile(r"\b(?:last|yesterday|ago|earlier|recently|this (?:week|morning|month)|weekend|today|next|monday|tuesday|wednesday|thursday|friday|saturday|sunday)\b|上周|上个|去年|昨天|前天|最近|上个月|今天|星期|周末|刚刚|前几天|几年前|那天|下周")
EN_CATEGORIES = [
    ("sport exercise workout fitness physical", "swim hiking hike running cycling bicycle bike soccer football basketball volleyball tennis baseball yoga gym dance skiing skate climbing training marathon surfing boxing"),
    ("hobby hobbies interest pastime activity recreation leisure", "paint draw read music write book sport hike cook garden swim photography travel dance volunteer craft art guitar play collect"),
    ("emotion emotional feel feeling reaction", "happy sad excited terrified frightened anxious relieved glad proud worried nervous angry upset stress afraid grateful disappointed"),
    ("travel vacation destination trip visit", "fly flight trip hotel tour journey explore country city beach sightseeing vacation abroad visit"),
    ("art creative artwork paint", "draw sketch canvas mural watercolor pottery sculpture painting exhibition artist gallery design photography"),
    ("pet animal", "cat dog kitten puppy bird adoption rescue shelter rabbit horse"),
    ("food cuisine dish cook", "recipe pasta pizza meat fish bread vegetable cake dessert salad soup dinner lunch baking restaurant"),
    ("instrument music musical concert", "play piano guitar violin drum jazz band singer orchestra song festival performance"),
    ("charity volunteer community support", "donate donation fundraiser shelter campaign help mentor mentoring service group advocate organization"),
]
ZH_CATEGORIES = [
    ("运动 体育 锻炼 健身", "跑步 游泳 篮球 足球 排球 网球 骑行 爬山 徒步 滑雪 瑜伽 舞蹈 健身"),
    ("爱好 兴趣 休闲 活动", "绘画 画画 阅读 看书 音乐 乐器 摄影 旅行 旅游 运动 烹饪 写作 手工"),
    ("情感 感受 心情 心态 反应", "开心 高兴 难过 兴奋 紧张 担心 害怕 激动 伤心 高兴 生气 自豪 感动 焦虑"),
    ("音乐 乐器 演奏", "钢琴 小提琴 大提琴 吉他 乐队 唱歌 音乐会"),
    ("艺术 创作", "作品 绘画 画画 摄影 雕塑 设计 画展 画廊 写作"),
    ("旅行 旅游 度假", "景点 酒店 航班 机票 景区 游玩 古城 民宿 出发"),
    ("宠物 动物", "小狗 小猫 狗狗 猫咪 领养 收容"),
]
MONTHS = ("january february march april may june july august september october november december").split()
MONTH_NUM = {name: i for i, name in enumerate(MONTHS, 1)}
MONTH_NUM.update({name[:3]: i for i, name in enumerate(MONTHS, 1)})
MONTH_NUM["sept"] = 9
MONTH_RE = r"\b(" + "|".join(sorted(MONTH_NUM, key=len, reverse=True)) + r")\b\.?"
MDY = re.compile(MONTH_RE + r"\s+(\d{1,2})(?:st|nd|rd|th)?(?:,?\s+((?:18|19|20)\d\d))?\b")
DMY = re.compile(r"\b(\d{1,2})(?:st|nd|rd|th)?\s+(?:of\s+)?" + MONTH_RE + r"(?:,?\s+((?:18|19|20)\d\d))?\b")
ISO = re.compile(r"(?<!\d)(\d{4})[-/年.](\d{1,2})[-/月.](\d{1,2})(?!\d)")
ZH_DATE = re.compile(r"(?<!\d)(\d{1,2})月(\d{1,2})(?:日|号)?")
CLOCK = re.compile(r"(?<!\d)(\d{1,2}):(\d{2})(?:\s*([ap])\.?m\.?)?")


@lru_cache(maxsize=20000)
def date_keys(s):
    dates = []
    for y, m, d in ISO.findall(s):
        dates.append((int(y), int(m), int(d)))
    for m, d, y in MDY.findall(s):
        dates.append((int(y or 0), MONTH_NUM[m], int(d)))
    for d, m, y in DMY.findall(s):
        dates.append((int(y or 0), MONTH_NUM[m], int(d)))
    if not dates:
        dates = [(0, int(m), int(d)) for m, d in ZH_DATE.findall(s)]
    c = CLOCK.search(s)
    minute = -1
    if c:
        h, m, ap = c.groups()
        hour = int(h) if not ap else int(h) % 12 + 12 * (ap == "p")
        minute = hour * 60 + int(m)
    return dates, minute


def day_matches(a, b):
    return a[1:] == b[1:] and (not a[0] or not b[0] or a[0] == b[0])


def chunks(q):
    # Independent clauses of a chronology or a quoted comparison can have different evidence.
    listed = re.split(r"(?:^|\n)\s*(?:[a-h][.)]|\d[.)])\s+", q)
    if len(listed) > 2:
        return listed[1:9]
    quoted = re.findall(r'[“「『"]([^”」』"\n]{3,100})[”」』"]', q)
    return quoted[:6] if len(quoted) >= 2 else []


# Query cues and realizations of an attribute in an ordinary conversation.
SLOT_PATTERNS = [
    (r"duration|how long|lasts? longer|last(?:s|ing)? (?:for|one|two|three|four|five|six|seven|eight|nine|ten|a )",
     r"\b(?:day|week|month|hour)s?[- ](?:long|event|program)|\b(?:lasts?|duration|spans?|stretch(?:es)?)\b|(?:\d+|one|two|three|four|five|six|seven|eight|nine|ten|a)[- ](?:day|week|month|hour)s?\b"),
    (r"scale|capacity|how many (?:people (?:will |can )?attend|attendees)|(?:hundred|thousand) (?:people|attendees)|participants?",
     r"scale|capacity|\b(?:hundred|thousand|\d{2,}) (?:people|participants?|attendees?|guests)|attended by|audience of|expecting.{0,15}(?:people|attendees)"),
    (r"scheduled?|what time|what date|\bwhen\b",
     r"\d\s*(?::\d\d|[ap]m\b)|monday|tuesday|wednesday|thursday|friday|saturday|sunday|\b(?:january|february|march|april|may|june|july|august|september|october|november|december) \d"),
    (r"location|located|\bwhere\b|\bvenue|hometown|\blive[sd]?\b|based in|city",
     r"located|location|lives? in|hometown|based (?:in|out of)|from [a-z]+(?: [a-z]+)?,|taking place in|held (?:at|in)|venue|, (?:[a-z]{2})\b"),
    (r"\bage\b|\bolder\b|how old|years? old|younger", r"\b\d{1,3}[- ]years?[- ]old\b|\bage[ds]?\b|just turned"),
    (r"height|\btall(?:er)?\b|centimet", r"\bheight|\btall\b|\b\d+\s*(?:cm|centim)"),
    (r"birthday|date of birth|\bborn\b", r"birthdays?|\bborn\b"),
    (r"contact number|phone number|telephone|\bdigits?\b|\b\d{8,}\b", r"\d{7,}|contact number|phone number"),
    (r"e-?mail", r"@|e-?mail"),
    (r"hobb|interests?|pastime|likes? to", r"hobb|pastime|enjoys?\b|loves?\b|passionate about|interests?\b|likes? to"),
    (r"education|degree|academic|graduat", r"degree|master's|bachelor|diploma|education|phd|ph\.d|graduat"),
    (r"job|position|occupation|profession|responsibilit|do for (?:a )?living", r"works? as|job|responsib|position|profession|career|occupied|in charge"),
    (r"income|salary|earn|paid", r"salary|income|earns?|\$\d|per (?:year|month)"),
    (r"(?:what|whose|the) name|letters (?:are )?in", r"name(?:'s| is|d)\b|introduce|tell you about my"),
]
SLOTS = [(re.compile(q), re.compile(d)) for q, d in SLOT_PATTERNS]
GENERIC_ATTR = {stem(w) for w in """what who when where person someone event activity people schedule planned
location located duration last longer long time scale capacity attendee attending attend around someone
description describe fit digit number contact sum main many letter date upcoming organized scheduled
age name position event activity whose has have hometown work hobby hobbyist venue take place""".split()}
CORRECTION = re.compile(r"\b(?:correct(?:ion|ed|ing)?|mistak(?:e|en)|clarif(?:y|ication)|misspoke|mixed up|actually|update|turns out|instead|rather than|no longer|i was wrong)\b")
SEEK = re.compile(r"besides|other than|aside from|apart from|looking for|recommend|suggest|something (?:new|different)|any (?:good|ideas)|haven't (?:seen|read|tried)")
ENJOY = re.compile(r"(?:i(?:'m| am)?|i also|i really|i absolutely|i particularly|i've always) (?:love|enjoy|like|prefer|a (?:big |huge )?fan|really into)|my favou?rite|soft spot|i'm (?:a big fan|really into)|special place in my")


PROPER = re.compile(r"\b[A-Z][A-Za-z-]{2,}(?:\s+(?:[A-Z][A-Za-z-]+|20\d\d)){0,3}")
NOT_NAMES = set("absolutely actually definitely exactly sure thanks great user assistant yes true that it the my his her she he they you i wow well yeah and but terrific fantastic wonderful really having sounds".split())
NUMBERS = "zero one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen seventeen eighteen nineteen".split()
NUMBER_WORD = {w:i for i,w in enumerate(NUMBERS)}
NUMBER_WORD.update({w:i*10 for i,w in enumerate("zero ten twenty thirty forty fifty sixty seventy eighty ninety".split())})
NUMBER_WORD["a"] = 1
QUANTITY = re.compile(r"\b(\d+(?:,\d{3})*|(?:(?:hundred|thousand|" + "|".join(NUMBER_WORD) +
                      r")(?:[ -](?:hundred|thousand|" + "|".join(NUMBER_WORD) + r")){0,4}))[ -]+(centimet\w*|cm\b|years?[- ]old|days?\b|weeks?\b|months?\b|attendees?\b|people\b|participants?\b)")


def quantities(text):
    values = []
    for number, unit in QUANTITY.findall(text):
        if number[0].isdigit():
            value = float(number.replace(",",""))
        else:
            value = large = 0
            for word in re.split(r"[ -]+",number):
                if word == "hundred":
                    value = max(1,value)*100
                elif word == "thousand":
                    large += max(1,value)*1000
                    value = 0
                else:
                    value += NUMBER_WORD[word]
            value += large
        if unit.startswith(("day","week","month")):
            value *= 7 if unit.startswith("week") else (30 if unit.startswith("month") else 1)
            kind = "duration"
        elif unit.startswith(("cent","cm")):
            kind = "height"
        elif unit.startswith("year"):
            kind = "age"
        else:
            kind = "capacity"
        values.append((kind,value))
    return values


class LatentSpace:
    """Lanczos projection of the bank's TF-IDF matrix, in document space."""
    def __init__(self, frequencies, idf, text, dimensions):
        vocabulary = {}
        rows = []
        n = len(text)
        for tf in frequencies:
            row = []
            for term, count in tf.items():
                inv = idf[term]
                if inv < .55 or inv > math.log((n+1)/2.45):
                    continue
                j = vocabulary.setdefault(term, len(vocabulary))
                w = inv ** .72 * count / (1.5 + count)
                if len(term) == 1 and HAN.fullmatch(term):
                    w *= .52
                row.append((j, w))
            length = math.sqrt(sum(w*w for j,w in row)) or 1
            rows.append([(j, w/length) for j,w in row])
        self.basis = []
        self.diag = []
        self.off = []
        col_count = len(vocabulary)
        v = [(zlib.crc32(s.encode("utf-8")) + .5) / 2**32 - .5 for s in text]
        norm = math.sqrt(sum(x*x for x in v)) or 1
        v = [x/norm for x in v]
        for step in range(min(dimensions, n-1, col_count)):
            self.basis.append(v)
            tmp = [0.0] * col_count
            for r, x in zip(rows, v):
                for j, w in r:
                    tmp[j] += x*w
            z = [sum(w*tmp[j] for j,w in r) for r in rows]
            diag = sum(map(mul, v, z))
            self.diag.append(diag)
            z = [a-diag*b for a,b in zip(z,v)]
            if step:
                off = self.off[-1]
                z = [a-off*b for a,b in zip(z,self.basis[-2])]
            # Reorthogonalization keeps frequent corpus-wide topics from
            # consuming multiple directions through floating point roundoff.
            for u in self.basis:
                corr = sum(map(mul, u, z))
                if abs(corr) > 1e-11:
                    z = [a-corr*b for a,b in zip(z,u)]
            off = math.sqrt(sum(x*x for x in z))
            if off < 1e-9:
                break
            self.off.append(off)
            v = [x/off for x in z]
        self.den = [max(.002, sum(x*x for x in coords)) ** .35 for coords in zip(*self.basis)]

    def project(self, values):
        if not self.basis:
            return [0.0] * len(values)
        # Regularized least squares in the tridiagonal Krylov projection.
        b = [sum(map(mul, u, values)) for u in self.basis]
        diag = [x + 2.4 for x in self.diag]
        for k in range(1, len(b)):
            m = self.off[k-1] / diag[k-1]
            diag[k] -= m * self.off[k-1]
            b[k] -= m * b[k-1]
        b[-1] /= diag[-1]
        for k in range(len(b)-2, -1, -1):
            b[k] = (b[k] - self.off[k]*b[k+1]) / diag[k]
        y = [0.0] * len(values)
        for a,u in zip(b,self.basis):
            y = [old+a*x for old,x in zip(y,u)]
        return [a/d for a,d in zip(y,self.den)]


SEARCH_EQUIV = [s.split() for s in """
咽喉 嗓子 喉咙 咽部 咽痛
鼻涕 流涕 鼻塞 鼻腔
耳鸣 耳朵 嗡嗡声
牙龈 牙床 牙周 牙肉
异味 臭味 发臭 口臭 气味
脱发 掉头发 掉发 头发脱落
皮疹 疹子 红疹 红点 小疙瘩
瘙痒 发痒 痒痒 皮肤痒
水疱 水泡 起泡 起疱
皮损 破皮 破溃 擦伤 创面
咳嗽 干咳 咳痰 咳漱
胸闷 憋气 气短 呼吸困难
胃痛 胃疼 胃部 上腹痛
腹痛 肚子疼 肚子痛 腹部疼痛
胀气 腹胀 肚子胀 胃胀
腹泻 拉稀 拉肚子 稀便
大便 排便 粪便 便便
小便 排尿 尿液 尿尿
尿频 尿急 小便次数多
眩晕 晕眩 头晕 天旋地转
抽搐 抽筋 痉挛
骨折 断裂 断了 骨头断
软组织 扭伤 拉伤 挫伤
膝关节 膝盖 腿膝盖
踝关节 脚踝 脚腕
腕关节 手腕 腕部
颈椎 脖子 颈部
腰椎 腰部 腰背
眼睑 眼皮 眼部
近视 屈光不正 视力下降
新生儿 宝宝 婴儿 小宝宝 幼儿
妊娠 怀孕 有孕 孕期
月经 经血 例假 大姨妈
避孕 药具 安全套 节育
糖尿病 血糖 高血糖
肿胀 红肿 肿起来 肿大
肿物 肿块 包块 硬块 疙瘩
感染 炎症 发炎 感染性
血常规 血象 验血 抽血 化验血
影像 放射 拍片 摄片
免疫力 抵抗力 免疫功能
复发 反复 又犯 再次发作
遗传 家族史 家族性
愈合 长好 恢复 痊愈 自愈
恶化 加重 严重 变重
疼痛 疼 痛 隐痛 刺痛
起效 见效 有效 效果
手术 开刀 术后 切除
一侧 单侧 左边 右边
经常 反复 老是 总是 持续
正规医院 医院 门诊 就诊 就医
餐后 饭后 吃饭后 饭后服
服药 吃药 口服 用药 服用
清洗 冲洗 洗净 清洁
运动 锻炼 健身 活动
耳机 耳麦 头戴式 入耳式
移动电源 充电宝 充电器
无线 蓝牙 无绳
摄影 摄像 相机 摄影机 数码相机
手机套 手机壳 保护壳 保护套
连衣裙 裙子 女裙
外套 夹克 上衣 外衣
面霜 护肤霜 保湿霜
遮阳 防晒 防紫外线
正版 正品 官方 授权
小号 迷你 小型 便携
大容量 加大号 大号
耐用 耐磨 结实
旋转 转动 可调节
交易 贸易 生意 买卖 商业
开业 开张 开幕 营业 创业
宣传 推广 促销 营销 展示 广告
比赛 竞赛 锦标赛 赛事
组织 举办 策划 主办 开展
资金 预算 经费 开销 钱款
外貌 长相 形象 模样
身份 来历 出身 同名 起源
真相 揭露 谜团 秘密 解答 原因
制度 准则 宪法 共识 约束 原则
矛盾 缺陷 弊端 悖论 冲突
智能 意识 思想 思维 认知
结局 告别 终结 结束 命运
""".strip().splitlines()]


ZH_QUERY_SHELL = re.compile(r"请问(?:一下)?|我想(?:问|知道|咨询)|想咨询一下|医生你好|大夫您好|怎么(?:办|回事|样)|是怎么回事|是(?:什么|怎么)原因|可不可以|能不能|会不会|有没有|能否|是否|请教|有谁知道|哪位知道|有办法吗|这个情况|这种情况|需要注意什么|什么原因|怎么治疗|是什么|为什么|怎样|应该怎么|请说明|请指出")
EN_QUERY_SHELL = re.compile(r"\b(?:what|please|specific|specifically|which|does|did|narrator|according|identify|describe|author|question|following|main|benefits?|effects?|impact|current|healthiest|best|novel|approach)\b")
CLARIFY = re.compile(r"\b(?:actually|in fact|specifically|in particular|i've (?:just|recently)|by the way|reminds me|speaking of|turns out|what i mean|i personally|it was|it's called|my favorite|i remember)\b|其实|事实上|具体|我记得|原来|叫做|顺便|对了|最近|上[周个]|昨天")


class FuzzyTerms:
    def __init__(self,bank):
        self.grams = defaultdict(list)
        for w in bank.post:
            if 3<=len(w)<=30 and w.isascii() and not w.isdigit():
                for g in self.parts(w):
                    self.grams[g].append(w)
        self.cache = {}

    @staticmethod
    def parts(w):
        s = "^"+w+"$"
        return {s[i:i+3] for i in range(len(s)-2)}

    def near(self,w):
        if w in self.cache:
            return self.cache[w]
        gs = self.parts(w)
        pool = Counter()
        for g in sorted(gs,key=lambda g:len(self.grams.get(g,())))[:6]:
            p = self.grams.get(g,())
            if len(p)<950:
                pool.update(p)
        out=[]
        digits = re.findall(r"\d+",w)
        for t,n in pool.most_common(70):
            if t==w or re.findall(r"\d+",t)!=digits:
                continue
            ts=self.parts(t)
            sim=2*len(gs & ts)/(len(gs)+len(ts))
            pre=0
            for a,b in zip(t,w):
                if a!=b:break
                pre+=1
            if pre>=5 and min(len(w),len(t))-pre<=2:
                sim=max(sim,.50+.45*pre/max(len(w),len(t)))
            if sim>=.44:
                out.append((t,sim**3))
        self.cache[w]=heapq.nlargest(5,out,key=lambda e:(e[1],e[0]))
        return self.cache[w]

    def scores(self,bank,q):
        terms = Counter(english(q))
        weights = {}
        for w in terms:
            if not 3<=len(w)<=32 or w.isdigit():
                continue
            for t,v in self.near(w):
                capped = min(1,(bank.idf.get(w,3)+.4)/(bank.idf[t]+.4))
                weights[t]=max(weights.get(t,0),v*capped*(.36 if w in bank.post else 1))
        for a,b in re.findall(r"\b([a-z0-9]+)[-/ ]([a-z0-9]+)\b",q):
            combined=stem(a+b)
            if combined in bank.post and combined not in terms:
                weights[combined]=1
        result=[0.0]*bank.n
        bank.add_scores(result,weights)
        return result


class WordIndex:
    """Discover Chinese words from recurrence, cohesion, and observed phrase boundaries."""
    def __init__(self,bank):
        n = bank.n
        order = sorted(range(n),key=lambda i:bank.fingerprint[i]) if bank.fingerprint else range(n)
        runs = []
        used = 0
        for i in order:
            run = HAN.findall(bank.body[i])
            runs.extend(run)
            used += sum(map(len,run))
            if used>=1450000:
                break
        self.words = {}
        counts = Counter()
        whole = Counter(s for s in runs if 1<len(s)<=8)
        for s in runs:
            counts.update(s)
            counts.update(s[i:i+2] for i in range(len(s)-1))
        minimum = 3 if used>120000 else 2
        for length in range(3,8):
            extra = Counter()
            for s in runs:
                for j in range(len(s)-length+1):
                    if counts.get(s[j:j+length-1],0)>=minimum and counts.get(s[j+1:j+length],0)>=minimum:
                        extra[s[j:j+length]] += 1
            counts.update({w:f for w,f in extra.items() if f>=minimum})
        for w,f in counts.items():
            l = len(w)
            if l==1:
                self.words[w] = math.log((used+.5)/(f+.2))
                continue
            if f<minimum:
                continue
            split = max(counts.get(w[:j],1)*counts.get(w[j:],1) for j in range(1,l))
            cohesion = math.log((f+.1)*max(used,1)/(split+.3))
            if cohesion < .5 and not whole[w]:
                continue
            boundary = math.log1p(8*whole.get(w,0)/(f+1))
            penalty = max(0,(l-2)*.51 + max(0,l-4)*.48 + max(0,3-cohesion)*1.45 - boundary)
            self.words[w] = math.log((used+.5)/(f+.2)) + penalty
        self.unknown = math.log(used+1)+1
        self.post = {}
        self.length = []
        for i,body in enumerate(bank.body):
            terms = self.split(body)
            tf = Counter(terms)
            self.length.append(len(terms))
            for w,f in tf.items():
                p = self.post.get(w)
                if p is None:
                    p = self.post[w] = array("I")
                p.append((i<<8)|min(255,f))
        avg = sum(self.length)/max(1,n) or 1
        self.norm = [.55+.95*f/avg for f in self.length]
        self.n = n

    def cut(self,s):
        end = len(s)
        best = [0.0]*(end+1)
        nxt = [0]*end
        for i in range(end-1,-1,-1):
            score = self.words.get(s[i],self.unknown) + best[i+1]
            k = i+1
            for j in range(i+2,min(end,i+7)+1):
                cost = self.words.get(s[i:j])
                if cost is not None and cost+best[j]<score:
                    score = cost+best[j]
                    k=j
            best[i],nxt[i]=score,k
        i=0
        while i<end:
            j=nxt[i]
            yield s[i:j]
            i=j

    def split(self,text):
        words = english(text)
        for s in HAN.findall(text):
            words.extend(self.cut(s))
        return words

    def rank(self,bank,q):
        score = [0.0]*self.n
        terms = Counter(self.split(q))
        for w,qf in terms.items():
            posts = self.post.get(w,())
            inv = math.log((self.n+1)/(len(posts)+.5)) * (1+.25*math.log(qf))
            for item in posts:
                i,f = item>>8,item&255
                score[i] += inv*(.32+1.55*f/(f+self.norm[i]))
        return score


class TitleExpansion:
    """Expand terms that occur in paper titles with words from their abstracts."""
    def __init__(self, bank):
        self.title_docs = defaultdict(list)
        self.translations = {}
        for i,title in enumerate(bank.titles):
            for term in set(english(title)):
                self.title_docs[term].append(i)

    def related_words(self, bank, w):
        if w in self.translations:
            return self.translations[w]
        docs = self.title_docs.get(w,())
        if len(docs)<2:
            docs = [p>>8 for p in bank.post.get(w,())]
        if len(docs)>100:
            docs = heapq.nsmallest(100,docs,key=bank.fingerprint.__getitem__)
        counts = defaultdict(float)
        for i in docs:
            for term,freq in bank.forward[i].items():
                if term!=w and len(term)>2 and not term.isdigit():
                    counts[term] += freq/(1+freq)
        mass = {}
        for term,v in counts.items():
            if v<1.35:
                continue
            exp = len(docs)*len(bank.post[term])/bank.n
            lift = math.log((v+.5)/(.8+.65*exp))
            if lift>0:
                mass[term] = lift**1.4 * v**.6
        near = heapq.nlargest(18,mass.items(),key=lambda t:t[1])
        total = sum(v for _,v in near)
        self.translations[w] = [(t,v/total) for t,v in near]
        return self.translations[w]

    def translated(self,bank,q):
        weights = Counter()
        for w,f in bank.qweights(q).items():
            for t,p in self.related_words(bank,w):
                weights[t] += p*f*(.5+bank.idf[w])/(.5+bank.idf[t])
        values = [0.0]*bank.n
        bank.add_scores(values,weights)
        return values


class TopicIndex:
    """Soft spherical clustering of the current bank's texts for vocabulary mismatch."""
    def __init__(self, bank):
        n = bank.n
        self.n = n
        self.weight = {}
        for word, inv in bank.idf.items():
            if .46 < inv and len(bank.post[word]) >= 2 and not word.isdigit():
                self.weight[word] = inv**.68
        limit = 36
        def vector(i):
            tf = Counter(bank.tokenize(bank.body[i]))
            row = [(w, self.weight[w]*f/(f+1.4)) for w,f in tf.items() if w in self.weight]
            if len(row)>limit:
                row = heapq.nlargest(limit,row,key=lambda t:t[1])
            return self.unit(row)
        # Use a text-derived sample. Shuffling numeric labels cannot change the training texts.
        hashes = bank.fingerprint or [zlib.crc32(s.encode("utf8")) for s in bank.body]
        sample = heapq.nsmallest(min(n,16000),range(n),key=lambda i:(hashes[i],bank.body[i]))
        examples = {i:vector(i) for i in sample}
        count = min(len(sample), max(6, min(480, int(math.sqrt(n)*1.5))))
        centers = [examples[sample[j*len(sample)//count]] for j in range(count)]
        for _ in range(4):
            inverted = self.invert(centers)
            sums = [defaultdict(float) for center in centers]
            for i in sample:
                row = examples[i]
                near = self.nearest(row,inverted,2)
                if not near:
                    continue
                lead = near[0][1]
                for rank,(c,s) in enumerate(near):
                    support = 1 if rank==0 else .32*(s/lead)**4
                    for word,w in row:
                        sums[c][word] += support*w
            centers = [self.unit(heapq.nlargest(110,tf.items(),key=lambda t:t[1]))
                       if tf else old for tf,old in zip(sums,centers)]
        self.centers = self.invert(centers)
        self.k = count
        self.codes = array("H")
        self.strengths = array("f")
        self.mass = [0.0]*count
        for i in range(n):
            row = examples.get(i)
            near = self.nearest(vector(i) if row is None else row,self.centers,3)
            total = sum(s**3 for _,s in near) or 1
            for c,s in near:
                self.codes.append(c)
                self.strengths.append(s**3/total)
                self.mass[c] += s**3/total
            for _ in range(3-len(near)):
                self.codes.append(0)
                self.strengths.append(0)

    @staticmethod
    def unit(row):
        length = math.sqrt(sum(s*s for _,s in row)) or 1
        return [(w,s/length) for w,s in row]

    @staticmethod
    def invert(centers):
        inverted = defaultdict(list)
        for c,row in enumerate(centers):
            for word,weight in row:
                inverted[word].append((c,weight))
        return inverted

    @staticmethod
    def nearest(row,centers,k):
        scores = defaultdict(float)
        for word,w in row:
            for c,weight in centers.get(word,()):
                scores[c] += w*weight
        return heapq.nlargest(k,scores.items(),key=lambda t:t[1])

    def scores(self, bank, q, lexical):
        query = bank.qweights(q)
        direct = [0.0]*self.k
        for w,f in query.items():
            value = f*self.weight.get(w,0)
            for c,s in self.centers.get(w,()):
                direct[c] += s*value
        support = [0.0]*self.k
        best = heapq.nlargest(min(40,self.n),range(self.n),key=lexical.__getitem__)
        peak = lexical[best[0]] or 1
        for rank,i in enumerate(best):
            val = max(0,lexical[i]/peak)**3/(1+.09*rank)
            for j in range(3*i,3*i+3):
                support[self.codes[j]] += val*self.strengths[j]
        support = [v/(8+m)**.36 for v,m in zip(support,self.mass)]
        dmax = max(direct) or 1
        smax = max(support) or 1
        relevance = [.50*d/dmax + .50*s/smax for d,s in zip(direct,support)]
        result = []
        for j in range(0,len(self.codes),3):
            result.append(relevance[self.codes[j]]*self.strengths[j] +
                          relevance[self.codes[j+1]]*self.strengths[j+1] +
                          relevance[self.codes[j+2]]*self.strengths[j+2])
        return result


class SceneIndex:
    """Overlapping passages that stop at a chapter, date, or conversation boundary."""
    def __init__(self, bank):
        self.post = defaultdict(list)
        self.windows = []
        lengths = []
        docs = [set(bank.tokenize(t)) for t in bank.body]
        groups = bank.dates
        start = 0
        while start < bank.n:
            end = start+1
            while end<bank.n and groups[end]==groups[start]:
                end += 1
            widths = (5,14) if bank.name=="kmb" else (3,7)
            for size in widths:
                for first in range(start,end,max(1,size//2)):
                    last = min(first+size,end)
                    tf = Counter()
                    for words in docs[first:last]:
                        tf.update(words)
                    number = len(self.windows)
                    self.windows.append((first,last))
                    lengths.append(sum(tf.values()))
                    for w,f in tf.items():
                        self.post[w].append((number,f))
                    if last==end:
                        break
                if end-start<=size:
                    break
            start = end
        avg = sum(lengths)/max(1,len(lengths)) or 1
        self.norm = [.8+1.2*x/avg for x in lengths]

    def scores(self,bank,q):
        weights = bank.qweights(q)
        for w,v in bank.expansion(q,weights).items():
            weights.setdefault(w,.5*v)
        count = len(self.windows)
        values = [0.0]*count
        for w,qw in weights.items():
            posts = self.post.get(w,())
            idf = math.log((count+1)/(len(posts)+.5))
            for j, f in posts:
                values[j] += qw*idf*(.34+1.6*f/(f+self.norm[j]))
        result = [0.0]*bank.n
        for (first,last),s in zip(self.windows,values):
            if s<=0:
                continue
            middle = (first+last-1)/2
            for i in range(first,last):
                val = s*(1-.32*abs(i-middle)/(last-first))
                if val>result[i]:
                    result[i]=val
        return result


EVENT_STOP = {stem(w) for w in ("action reaction respond reaction narrator thought feeling situation experience decision specific statement mental internal external identify relationship physical event significance describe happening happened").split()}


class PassageTranslation:
    """Estimate word translations from two fields of the same incoming document.

    Titles and opening clauses act as short descriptions. The latent alignment
    assigns each description term to words in the rest of that document.
    """
    def __init__(self,bank):
        pairs = []
        co = defaultdict(Counter)
        order = heapq.nsmallest(min(6500,bank.n),range(bank.n),key=bank.fingerprint.__getitem__)
        vocab = {w for w,p in bank.post.items() if len(w)>1 and 2<=len(p)<=.35*bank.n}
        for i in order:
            body = bank.body[i]
            left,_,right=body.partition("\n")
            if not right: continue
            def salient(text,k):
                tf=Counter(w for w in bank.tokenize(text) if w in vocab)
                return heapq.nlargest(k,tf,key=lambda w:(bank.idf[w]**.75*(1+math.log(tf[w])),w))
            query = salient(left,10)
            words = salient(right,22)
            if not query or not words: continue
            pairs.append((query,words))
            for w in query:
                co[w].update(words)
        table = {}
        for w,hits in co.items():
            ranked = [(t,n) for t,n in hits.items() if t==w or n>=2]
            ranked.sort(key=lambda x:x[1]*bank.idf[x[0]]**.85,reverse=True)
            if ranked:
                table[w] = {t:.3 if t==w else n/(5+len(bank.post[t])) for t,n in ranked[:64]}
        del co
        for _ in range(3):
            counts = {w:dict.fromkeys(tt,0.0) for w,tt in table.items()}
            total = Counter()
            for query,words in pairs:
                for w in query:
                    tt = table.get(w)
                    if not tt: continue
                    hits = [(t,tt[t]) for t in words if t in tt]
                    norm = .005+sum(p for _,p in hits)
                    for t,p in hits:
                        v = p/norm
                        counts[w][t] += v
                        total[t] += v
            table = {w:{t:(v+(2 if t==w else .04))/(total[t]+2) for t,v in tt.items()} for w,tt in counts.items()}
        self.words = {}
        for w,tt in table.items():
            choices=[(t,p*len(bank.post[t])**.4) for t,p in tt.items() if t!=w]
            head=heapq.nlargest(12,choices,key=lambda x:(x[1],x[0]))
            tot=sum(v for _,v in head)
            if tot:
                self.words[w]=[(t,v/tot) for t,v in head]

    def score(self,bank,q):
        query = bank.qweights(q)
        weights = Counter()
        for w,f in query.items():
            for t,p in self.words.get(w,()):
                weights[t] += f*p*(.5+bank.idf[w])/(.5+bank.idf[t])
        scores=[0.0]*bank.n
        bank.add_scores(scores,weights)
        return scores


def query_coverage(bank,q):
    terms = [w for w in bank.segments(ZH_QUERY_SHELL.sub(" ",q))+english(q) if w]
    scores = [0.0]*bank.n
    for w in set(terms):
        p = bank.post.get(w,()) if w.isascii() else bank.span_postings(w)
        value = math.log((bank.n+1)/(len(p)+.5))
        for v in p:
            scores[v>>8]+=value
    return scores



class CalendarEvidence:
    """Ground explicit query dates in event timestamps and relative utterances."""
    def __init__(self,bank,docs):
        self.rows=[]
        self.narrated=bank.name=="kmb"
        dates={}
        for i,raw in enumerate(docs):
            stamp=bank.dates[i]
            if stamp not in dates:
                items,_=date_keys(stamp)
                ref=self.as_date(items[0]) if items else None
                dates[stamp]=ref
            ref=dates[stamp]
            valid=[]
            minute=-1
            if self.narrated:
                m=re.match(r"at (\d{4}-\d{2}-\d{2})[t ](\d\d):(\d\d)",raw["text"][:45],re.I)
                if m:
                    minute=int(m[2])*60+int(m[3])
                    if ref is None:
                        try: ref=date.fromisoformat(m[1])
                        except ValueError: pass
            elif ref is not None:
                t=bank.body[i]
                mark=ref.toordinal()
                for pat,delta in ((r"yesterday|昨天",-1),(r"tomorrow|明天",1),
                                  (r"day before yesterday|前天",-2),(r"day after tomorrow|后天",2),
                                  (r"(?:a|one) week ago|一周前|一星期前",-7)):
                    if re.search(pat,t):
                        valid.append(mark+delta)
                for n in re.findall(r"\b(\d{1,2}) days? ago|(\d{1,2})天前",t):
                    valid.append(mark-int(n[0] or n[1]))
                weekdays="monday tuesday wednesday thursday friday saturday sunday".split()
                for d,word in enumerate(weekdays):
                    if "last "+word in t:
                        valid.append(mark-((ref.weekday()-d)%7 or 7))
                for parts in date_keys(t)[0][:5]:
                    day=self.as_date((parts[0] or ref.year,parts[1],parts[2]))
                    if day: valid.append(day.toordinal())
            self.rows.append((ref,minute,tuple(valid)))

    @staticmethod
    def as_date(parts):
        try:
            return date(*parts)
        except (ValueError,OverflowError):
            return None

    def score(self,bank,q,scores):
        full,clock=date_keys(q)
        cn_dates=re.findall(r"(?:(\d{4})年)?(\d{1,2})月(\d{1,2})[日号]",q)
        if cn_dates:
            full=[(int(y or 0),int(m),int(d)) for y,m,d in cn_dates]
        years={int(y) for y in re.findall(r"(?<!\d)((?:18|19|20)\d\d)(?!\d)",q)}
        months={int(m) for m in re.findall(r"(\d{1,2})月",q)}
        for w in re.findall(r"[a-z]+",q):
            if w in MONTH_NUM and (w!="may" or years or full or re.search(r"\b(?:in|of|during|last) may\b",q)):
                months.add(MONTH_NUM[w])
        if not (full or months or years):
            return None
        part=None
        if self.narrated:
            if re.search(r"\bmorning\b|at dawn",q): part=(4,12)
            elif re.search(r"\bafternoon\b",q): part=(12,18)
            elif re.search(r"\bevening\b|at dusk",q): part=(17,23)
            elif re.search(r"\bnight\b|midnight",q): part=(20,5)
        peak=max(scores) or 1
        out=[0.0]*bank.n
        for i,(ref,minute,relative) in enumerate(self.rows):
            if not ref:continue
            if full:
                match=0.0
                for y,m,d in full:
                    day=self.as_date((y or ref.year,m,d))
                    if not day:continue
                    ordinal=day.toordinal()
                    diff=abs(ordinal-ref.toordinal())
                    if self.narrated:
                        val=1.0 if diff==0 else .09/(1+diff)
                    else:
                        val=1.0 if diff==0 else .48/(1+.24*diff)
                        if ordinal in relative:
                            val=1.12
                    match=max(match,val)
            else:
                match=float((not years or ref.year in years) and (not months or ref.month in months))
            if minute>=0:
                if clock>=0:
                    match*=.32+.90/(1+abs(minute-clock)/70)
                elif part:
                    a,b=part
                    hour=minute//60
                    inside=a<=hour<b if a<b else hour>=a or hour<b
                    if inside: match*=1.23
            out[i]=match*(.20+.80*max(0,scores[i]/peak))
        return out



class Index:
    def __init__(self, docs, name):
        self.name = name
        self.mem = name not in EN_SEARCH and name not in ZH_SEARCH
        self.zh = name in ZH_SEARCH or name in {"hive", "perltqa", "locomo_zh"} or name.startswith("cpzh")
        self.tokenize = chinese if self.zh else english
        self.ids = [d["id"] for d in docs]
        self.n = len(docs)
        self.body = []
        self.role = []
        self.dates = []
        self.fields = []
        self.entities = []
        self.entity_df = Counter()
        self.chapter = [d.get("chapter", "") for d in docs] if name == "hive" else []
        self.headings = {}
        self.title_groups = defaultdict(list)
        self.titles = []
        self.forward = []
        self.span_cache = {}
        self.related = {}
        self.acronyms = defaultdict(Counter)
        self.arg_vec = []
        self.arg_role = []
        self.arg_exact = defaultdict(list)
        self.post = {}
        self.length = []
        self.session_ids = []
        session_map = {}
        session_tf = []
        title_boost = {"scifact": 3, "nfcorpus": 4, "scidocs": 4, "arguana": 1}.get(name, 0)
        for i, doc in enumerate(docs):
            body = normalize(doc["text"])
            role = str(doc.get("speaker", "")).lower()
            if name == "convomem" and ":" in body:
                role, body = body.split(":", 1)
                role = role.strip()
            if name == "kmb":
                tags = re.findall(r"(?:^|\n)(background|mind|action|dialogue|environment|inner thought):\s*(.*?)(?=\n(?:background|mind|action|dialogue|environment|inner thought):|$)", body, re.S)
                self.fields.append({key for key,value in tags if value.strip() not in {"", "none"}})
                body = re.sub(r"^at \d{4}-\d\d-\d\d[t ]\d\d:\d\d(?::\d\d)?", "", body)
                body = re.sub(r"(?:background|mind|action|environment|dialogue|inner thought):\s*(?:none\b)?", " ", body)
            self.body.append(body)
            if self.mem:
                self.role.append(role)
                self.dates.append(str(doc.get("date", "")).lower())
            if name == "hive":
                for heading in re.findall(r"(?:^|\n)\s*#+\s*(第[^\s章]{1,8}章[^\n\r]*)", body):
                    self.headings[heading.split("章")[0] + "章"] = self.chapter[i]
            words = self.tokenize(body)
            tf = Counter(words)
            length = len(words)
            if name in {"kmb","locomo","locomo_zh","realtalk"}:
                date = doc.get("date")
                if date not in session_map:
                    session_map[date] = len(session_tf)
                    session_tf.append(Counter())
                index = session_map[date]
                self.session_ids.append(index)
                session_tf[index].update(tf.keys())
            if name == "membench":
                entities = {v.lower() for v in PROPER.findall(doc["text"]) if v.lower() not in NOT_NAMES}
                entities.update(re.findall(r"\bmy (?:brother|sister|son|daughter|boss|uncle|aunt|niece|nephew|cousin|subordinate|mother|father|dad|mom)\b",body))
                self.entities.append(entities)
                self.entity_df.update(entities)
            if title_boost:
                title, sep, rest = body.partition("\n")
                if not sep and name == "arguana":
                    title, rest = "", body
                self.titles.append(title)
                if name == "arguana":
                    self.title_groups[title].append(i)
                    rest = rest.strip()
                    self.arg_exact[rest].append(i)
                    vec, role = self.argument_terms(rest)
                    self.arg_vec.append(vec)
                    self.arg_role.append(role)
                tt = Counter(english(title))
                for term, count in tt.items():
                    tf[term] += title_boost * count
                self.forward.append(tf)
                if name != "arguana":
                    for short, phrase in re.findall(r"([A-Z][A-Z0-9-]{1,8})\s*\(([A-Za-z][a-zA-Z -]{6,75})\)", doc["text"]):
                        pieces = phrase.lower().split()
                        if len(pieces) > 1 and pieces[0][0] == short[0].lower():
                            self.acronyms[stem(short.lower())].update(english(normalize(phrase)))
                    for match in re.finditer(r"\(([A-Z][A-Z0-9-]{1,8})\)", doc["text"]):
                        short = match[1].lower().replace("-", "")
                        before = re.findall(r"[a-zA-Z0-9]+", doc["text"][max(0,match.start()-140):match.start()].lower())
                        for size in range(len(short), min(len(before), len(short)+3)+1):
                            pieces = before[-size:]
                            initials = "".join(w[0] for w in pieces if w not in STOP)
                            if initials == short:
                                self.acronyms[stem(short)].update(stem(w) for w in pieces if w not in STOP)
                                break
            self.length.append(length)
            for term, count in tf.items():
                posts = self.post.get(term)
                if posts is None:
                    posts = self.post[term] = array("I")
                posts.append((i << 8) | min(count, 255))
        avg = sum(self.length) / max(1, self.n) or 1
        k, b = (1.2, .58) if self.mem else (1.15, .66)
        self.norm = [k * (1 - b + b * v / avg) for v in self.length]
        self.idf = {t: math.log((self.n + 1) / (len(p) + .5)) for t, p in self.post.items()}
        self.roles = set(self.role) - {"", "user", "assistant", "助手", "ai助手"}
        self.role_pattern = None
        if self.roles and name in {"locomo","locomo_zh","realtalk","tmd"}:
            patterns = []
            for role in sorted(self.roles,key=lambda r:(-len(r),r)):
                escaped = re.escape(role)
                if re.search("[a-z0-9]",role):
                    escaped = r"(?<![a-z0-9])"+escaped+r"(?![a-z0-9])"
                patterns.append(escaped)
            self.role_pattern = re.compile("|".join(patterns))
        self.typical_length = {}
        if name in {"lme", "convomem"}:
            for role in set(self.role):
                lengths = sorted(len(s) for s,r in zip(self.body,self.role) if r==role)
                self.typical_length[role] = lengths[len(lengths)//2]
        self.fingerprint = [zlib.crc32(t.encode("utf-8")) for t in self.body] if not self.mem else []
        self.session_post = defaultdict(list)
        self.n_sessions = len(session_tf)
        if len(session_tf)>1:
            lens = [sum(tf.values()) for tf in session_tf]
            avg_session = sum(lens)/len(lens) or 1
            for j,tf in enumerate(session_tf):
                norm = .5 + 1.8*lens[j]/avg_session
                for w,f in tf.items():
                    self.session_post[w].append((j, f/(f+norm)))
        self.spell = defaultdict(list)
        if name in EN_SEARCH or name in {"kmb", "locomo"}:
            for w in self.post:
                if len(w) >= 5 and w.isalpha():
                    self.spell[w[:4]].append(w)
        self.graph = self.document_graph() if name in {"nfcorpus", "scidocs", "scifact"} else []
        self.title_post = defaultdict(list)
        self.cos_post = defaultdict(list)
        if name in {"scidocs","scifact"}:
            titles = [Counter(english(t)) for t in self.titles]
            avg = sum(sum(t.values()) for t in titles)/max(1,self.n) or 1
            for i,(title,tf) in enumerate(zip(titles,self.forward)):
                norm = 1.2*(.42+.58*sum(title.values())/avg)
                for w,f in title.items():
                    self.title_post[w].append((i,.21+1.8*f/(f+norm)))
                if name == "scidocs":
                    v = {w:self.idf[w]**.82*(1+math.log(f)) for w,f in tf.items()}
                    length = math.sqrt(sum(x*x for x in v.values())) or 1
                    for w,x in v.items():
                        self.cos_post[w].append((i,x/length))
        dim = {"nfcorpus": 110, "locomo": 44}.get(name, 0)
        self.latent = None
        if dim and 12 < self.n <= 7000:
            freq = self.forward or (Counter(self.tokenize(s)) for s in self.body)
            self.latent = LatentSpace(freq, self.idf, self.body, dim)
        if self.arg_vec:
            self.arg_weight = {}
            for title, members in self.title_groups.items():
                df = Counter()
                for i in members:
                    df.update(self.arg_vec[i].keys())
                weight = {w: (.7 + math.log((len(members) + 1) / (f + .5))) *
                          (.5 + self.idf.get(w, 1)) ** .7 for w, f in df.items()}
                self.arg_weight[title] = weight
                for i in members:
                    self.arg_vec[i] = self.arg_unit(self.arg_vec[i], weight)
        if self.chapter:
            self.chapter_centers = [0.0]*self.n
            groups = defaultdict(list)
            for i,c in enumerate(self.chapter):
                groups[c].append(i)
            for group in groups.values():
                terms = [{w for w in self.tokenize(self.body[i]) if len(w)>1} for i in group]
                counts = Counter(w for bag in terms for w in bag)
                for i, bag in zip(group,terms):
                    self.chapter_centers[i] = sum(self.idf[w]*(counts[w]-1)**.8 for w in bag)/(len(bag)+15)**.65
        self.topics = None
        self.scenes = None
        self.paper_links = None
        if name == "hive":
            self.chapter_text = defaultdict(Counter)
            self.chapter_tf = Counter()
            for ch,body in zip(self.chapter,self.body):
                self.chapter_text[ch].update(chinese(body))
            for tf in self.chapter_text.values():
                self.chapter_tf.update(tf.keys())
        if self.n >= 20 and name=="nfcorpus":
            self.paper_links = TitleExpansion(self)
        if self.n>=50 and name=="locomo":
            self.topics = TopicIndex(self)
        if self.n>=10 and name in {"kmb","locomo"}:
            self.scenes = SceneIndex(self)
        self.word_index = WordIndex(self) if name == "MMarcoRetrieval" else None
        self.fuzzy = FuzzyTerms(self) if name in {"arguana","scifact"} else None
        self.calendar=CalendarEvidence(self,docs) if name in {"kmb","locomo","locomo_zh"} else None
        self.translation = PassageTranslation(self) if name=="nfcorpus" and self.n>=100 else None
        self.average_chars = sum(map(len,self.body))/max(1,self.n) or 1

    @staticmethod
    def argument_terms(s):
        boundary = re.search(r"\s{2,}", s[:245])
        lead = s[:boundary.start()] if boundary else " ".join(s.split()[:25])
        role = .0
        if boundary and len(lead.split()) <= 37:
            role = .72 if lead.endswith((".", "!", "?", "]", ")")) else .98
        vec = Counter(english(s))
        for w in english(lead):
            vec[w] += 2
        return vec, role

    @staticmethod
    def arg_unit(tf, weight):
        v = {w: (1 + math.log(f)) * math.sqrt(weight[w]) for w, f in tf.items() if w in weight}
        norm = math.sqrt(sum(z*z for z in v.values())) or 1
        return {w: z / norm for w, z in v.items()}

    @staticmethod
    def dot(a, b):
        if len(a) > len(b):
            a, b = b, a
        return sum(v * b.get(w, 0) for w, v in a.items())

    def debate_scores(self, q, scores):
        exact_ids = set(self.arg_exact.get(q.strip(),()))
        best = heapq.nlargest(min(60, self.n), range(self.n), key=scores.__getitem__)
        peak = scores[best[0]] or 1
        topics = {}
        for i in best:
            title = self.titles[i]
            if title not in topics:
                topics[title] = scores[i] / peak
        if exact_ids:
            topics = dict.fromkeys(sorted({self.titles[i] for i in exact_ids}),1)
        qtf, _ = self.argument_terms(q)
        for title, prior in list(topics.items())[:7]:
            members = self.title_groups[title]
            vec = self.arg_unit(qtf, self.arg_weight[title])
            # Bound inference on a large shared heading. Rank candidates from
            # that heading by the claim text before comparing competing claims.
            if len(members) > 100:
                members = heapq.nlargest(88, members, key=lambda i:
                    self.dot(vec,self.arg_vec[i]) + .18*scores[i]/peak)
            rivals = [i for i in members if self.arg_role[i] > .6 and i not in exact_ids]
            if len(members) > 80 and len(rivals) > 18:
                rivals = heapq.nlargest(18,rivals,key=lambda i:self.dot(vec,self.arg_vec[i]))
            matrix = []
            if len(members) <= 80:
                # Competing claims and replies in the same debate share
                # vocabulary. Downweight replies already explained by another claim.
                for row_id, row in [(None,vec)] + [(i,self.arg_vec[i]) for i in rivals]:
                    row_score = [0 if j==row_id or (row_id is None and j in exact_ids) else math.exp(13.5*(self.dot(row,self.arg_vec[j])-.22*self.arg_role[j])) for j in members]
                    matrix.append(row_score)
                demand = [1.0]*len(members)
                for _ in range(6):
                    new = [0.0]*len(members)
                    for row in matrix:
                        total = 1.2 + sum(w*d for w,d in zip(row,demand))
                        for c,w in enumerate(row):
                            new[c] += w/total
                    demand = [1/(.40 + v) for v in new]
                balanced = [w*d for w,d in zip(matrix[0],demand)]
                best_b = max(balanced) or 1
            else:
                balanced = [0.0]*len(members)
                best_b = 1
            for pos,j in enumerate(members):
                if j in exact_ids:
                    scores[j] = -1
                    continue
                v = self.arg_vec[j]
                sim = self.dot(vec, v)
                rival = max((self.dot(v, self.arg_vec[i]) for i in rivals if i != j), default=0)
                scores[j] = peak * (.49 * scores[j] / peak + 2.65 * sim - 1.03 * rival +
                                    .74 * prior - .65 * self.arg_role[j] + (.86 if exact_ids else 0)
                                    + .27 * prior * balanced[pos]/best_b)

    def document_graph(self):
        # Local neighborhoods of abstracts provide a second path from a vocabulary
        # match to related papers that describe the same topic in other words.
        inverted = defaultdict(list)
        vectors = []
        for i, tf in enumerate(self.forward):
            v = {w: (self.idf[w] ** .80) * f / (1.7 + f) for w, f in tf.items()
                 if len(w) > 1 and 1 < len(self.post[w]) < min(self.n * .27,850) and not w.isdigit()}
            norm = math.sqrt(sum(x*x for x in v.values())) or 1
            v = [(w, x/norm) for w, x in v.items()]
            vectors.append(v)
            for w, a in v:
                inverted[w].append((i, a))
        graph = []
        for i, v in enumerate(vectors):
            matches = defaultdict(float)
            for w, a in heapq.nlargest(65, v, key=lambda e: e[1]):
                for j, b in inverted[w]:
                    matches[j] += a * b
            matches.pop(i, None)
            graph.append(heapq.nlargest(24, matches.items(), key=lambda e: e[1]))
        return graph

    def graph_scores(self, scores):
        ranked = heapq.nlargest(min(70, self.n), range(self.n), key=scores.__getitem__)
        peak = scores[ranked[0]]
        if peak <= 0:
            return
        spread = defaultdict(float)
        for r, i in enumerate(ranked):
            value = (scores[i] / peak) ** 2 / (1 + .035*r)
            for j, similarity in self.graph[i]:
                spread[j] += value * similarity ** 1.7
        if spread:
            scale = {"nfcorpus": .38, "scidocs": .49, "scifact": .12}[self.name]
            scale *= peak / (max(spread.values()) or 1)
            for j, v in spread.items():
                scores[j] += scale * v

    def qweights(self, q):
        cnt = Counter(self.tokenize(q))
        weights = {}
        for w, count in cnt.items():
            if w not in self.post:
                continue
            f = 1.0 + .45 * math.log(count)
            if self.zh and len(w) == 1 and "\u3400" <= w <= "\u9fff":
                f *= .46
            if self.zh and len(w) == 2 and HAN.fullmatch(w):
                association = self.idf.get(w[0], 0) + self.idf.get(w[1], 0) - self.idf[w]
                f *= max(.43, min(1.26, .79 + .11 * association))
            if self.mem and w in FILLER:
                f *= .22
            if self.name == "kmb" and w in {"action", "mind", "real", "world", "timeline", "event", "order"}:
                f *= .25
            weights[w] = f
        return weights

    def expansion(self, q, weights):
        result = {}
        if self.zh:
            if self.mem or self.name in {"MedicalRetrieval", "MMarcoRetrieval", "EcomRetrieval", "VideoRetrieval"}:
                for group in ZH_GROUPS:
                    if any(w in q for w in group):
                        for w in group:
                            if w in self.post and w not in weights:
                                result[w] = .43 if self.mem else .23
            if self.name.startswith("locomo"):
                for triggers, vocab in ZH_CATEGORIES:
                    if any(w in q for w in triggers.split()):
                        for w in vocab.split():
                            if w not in weights and w in self.post:
                                result[w] = max(result.get(w,0), .45)
            return result
        alpha = .22 if self.mem else (.27 if self.name == "nfcorpus" else .10)
        for w in set(english(q)):
            if w in FILLER and w not in ("currently", "name"):
                continue
            for t in EXPAND.get(w, ()):
                if t in self.post and t not in weights:
                    # Weak associations should not outweigh the observed query term.
                    size = min(1, (self.idf.get(w, 3) + .5) / (self.idf[t] + .5))
                    result[t] = max(result.get(t, 0), alpha * size)
            if w in self.acronyms:
                counts = self.acronyms[w]
                norm = max(counts.values(), default=1)
                for t, f in counts.most_common(7):
                    if t in self.post and t not in weights:
                        result[t] = max(result.get(t, 0), .70*f/norm)
            if len(w) < 4 or w in self.post or not self.spell:
                continue
            for t in self.spell.get(w[:4], ()):
                length = min(len(w), len(t))
                if (w[:length] == t[:length] or (length >= 6 and w[:length-1] == t[:length-1])) and abs(len(t)-len(w)) < 6:
                    result[t] = max(result.get(t, 0), .54 * length / max(len(t), len(w)))
        if self.name in {"locomo","realtalk","tmd"}:
            terms = set(english(q))
            for triggers, vocab in EN_CATEGORIES:
                if terms.intersection(english(triggers)):
                    for w in english(vocab):
                        if w not in weights and w in self.post:
                            result[w] = max(result.get(w,0), .34)
        return result

    def session_support(self, scores, q, peak):
        if not self.session_post:
            return
        values = [0.0]*self.n_sessions
        for w, weight in self.qweights(q).items():
            p = self.session_post.get(w)
            if p:
                v = weight*math.log((self.n_sessions+1)/(len(p)+.5))
                for j, tf in p:
                    values[j] += v*tf
        best = max(values)
        if best>0:
            strength = {"kmb":.62, "locomo":.32, "locomo_zh":.30, "cpzh":.15}.get(self.name,.21)
            if self.name=="kmb" and re.search(r"memor|trigger|remind|recall|arrange|order|chronolog",q):
                strength *= .43
            for i,j in enumerate(self.session_ids):
                scores[i] += strength*peak*(values[j]/best)**2

    def add_scores(self, scores, weights):
        norm = self.norm
        for term, weight in weights.items():
            p = self.post.get(term)
            if p is None:
                continue
            val = self.idf[term] * weight
            for packed in p:
                i = packed >> 8
                tf = packed & 255
                scores[i] += val * (0.21 + 1.8 * tf / (tf + norm[i]))

    def span_postings(self, w):
        if len(w) <= 2:
            return self.post.get(w, ())
        cached = self.span_cache.get(w)
        if cached is not None:
            return cached
        rare = min((self.post.get(w[i:i+2], ()) for i in range(len(w)-1)), key=len)
        result = array("I")
        for packed in rare:
            i = packed >> 8
            tf = self.body[i].count(w)
            if tf:
                result.append((i << 8) | min(255, tf))
        if len(self.span_cache) > 20000:
            self.span_cache.clear()
        self.span_cache[w] = result
        return result

    def segments(self, q):
        chosen = []
        for run in HAN.findall(q[:180]):
            size = len(run)
            cost = [0] + [1e9] * size
            prev = list(range(size+1))
            for hi in range(1, size+1):
                for lo in range(max(0, hi-7), hi):
                    w = run[lo:hi]
                    freq = len(self.span_postings(w))
                    if len(w) > 1 and not freq:
                        continue
                    info = math.log((self.n+1)/(freq+.5))
                    penalty = (0, 0, .55, 1.35, 2.85, 5.2, 8.5, 12.0)[hi-lo]
                    if freq < 3 and len(w)>2:
                        penalty += 1.15
                    v = cost[lo]+info+penalty
                    if v < cost[hi]:
                        cost[hi], prev[hi] = v, lo
            hi = size
            while hi:
                lo = prev[hi]
                chosen.append(run[lo:hi])
                hi = lo
        return chosen

    def segment_scores(self, q):
        scores = [0.0] * self.n
        for w in dict.fromkeys(self.segments(q)):
            p = self.span_postings(w)
            idf = math.log((self.n+1)/(len(p)+.5))
            for packed in p:
                i = packed >> 8
                f = packed & 255
                scores[i] += idf * (.25 + 1.65*f/(f+self.norm[i]))
        self.add_scores(scores, {w:1 for w in english(q) if w in self.post})
        return scores

    def lattice_scores(self, q):
        # Sum the probability of a term over plausible segmentations. A rare
        # accidental substring cannot monopolize a whole multi-character query.
        weights = Counter()
        def add_log(a,b):
            if a < b:
                a,b = b,a
            return a + math.log1p(math.exp(b-a)) if b>-1e29 else a
        for run in HAN.findall(q[:180]):
            n = len(run)
            edges = [[] for _ in range(n)]
            left = [-1e30]*(n+1)
            right = left.copy()
            left[0] = right[n] = 0
            for i in range(n):
                for j in range(i+1,min(i+8,n)+1):
                    w = run[i:j]
                    df = len(self.span_postings(w))
                    if j>i+1 and not df:
                        continue
                    inv = math.log((self.n+1)/(df+.5))
                    cost = inv + (0,0,.45,1.15,2.7,4.55,6.75,9.0,12.0)[j-i]
                    if df<3 and j-i>2:
                        cost += .9
                    lprob = -.85*cost
                    edges[i].append((j,w,lprob))
                    left[j] = add_log(left[j],left[i]+lprob)
            for i in range(n-1,-1,-1):
                for j,w,lp in edges[i]:
                    right[i] = add_log(right[i],right[j]+lp)
            for i,choices in enumerate(edges):
                for j,w,lp in choices:
                    p = math.exp(min(0,left[i]+lp+right[j]-left[n]))
                    if p>.025:
                        weights[w] = max(weights[w], p**.72)
        scores = [0.0]*self.n
        for w,weight in weights.items():
            posts = self.span_postings(w)
            info = weight*math.log((self.n+1)/(len(posts)+.5))
            for packed in posts:
                i=packed>>8
                tf=packed&255
                scores[i] += info*(.6+.9*tf/(tf+self.norm[i]))
        self.add_scores(scores,{w:1 for w in english(q) if w in self.post})
        return scores

    def equivalent_scores(self,q):
        scores=[0.0]*self.n
        extra={}
        for group in SEARCH_EQUIV+ZH_GROUPS:
            sources = [w for w in group if w in q]
            if not sources:
                continue
            importance = max(math.log((self.n+1)/(len(self.span_postings(w))+.65)) for w in sources)
            for t in group:
                if t in sources or len(t)<2:
                    continue
                p=self.span_postings(t)
                if p:
                    inv=math.log((self.n+1)/(len(p)+.5))
                    extra[t]=max(extra.get(t,0),min(importance,inv)*(.72 if len(t)>2 else .55))
        for t,w in extra.items():
            for packed in self.span_postings(t):
                i,f=packed>>8,packed&255
                scores[i]+=w*f/(f+self.norm[i])
        return scores

    def rerank(self,q,pool,scores):
        """Rescore the shortlist using compact matches and evidence form."""
        name = self.name
        peak = max(scores) or 1
        avg = self.average_chars
        if name in {"scidocs","convomem","arguana"}:
            for i in pool:
                if name == "scidocs":
                    title = self.titles[i] or self.body[i].partition("\n")[0]
                    delta = .45/(1+len(set(english(title)))/9)
                else:
                    length = math.tanh(math.log((len(self.body[i])+15)/(avg+15)))
                    delta = (.23 if name=="convomem" else -.10)*length
                scores[i] += peak*delta
            return
        if self.zh:
            core = ZH_QUERY_SHELL.sub(" ",q)
            terms = set(self.segments(core)+english(core))
            words = {}
            for w in terms:
                posting = self.post.get(w,()) if w.isascii() else self.span_postings(w)
                if posting:
                    words[w] = math.log((self.n+1)/(len(posting)+.5))
            mass = sum(words.values()) or 1
            width = max(10,len(core)*1.6)
            for i in pool:
                text = self.body[i]
                matched = {w for w in words if w in text}
                best = 0.0
                if len(matched)>1:
                    hits = sorted((m.start(),w) for w in matched for m in re.finditer(re.escape(w),text))
                    count = Counter()
                    value = 0.0
                    left = 0
                    for pos,w in hits:
                        if not count[w]:
                            value += words[w]
                        count[w] += 1
                        while hits[left][0] < pos-width:
                            old = hits[left][1]
                            count[old] -= 1
                            if not count[old]:
                                value -= words[old]
                            left += 1
                        best = max(best,value)
                delta = .45*best/mass
                if name == "MedicalRetrieval":
                    head = text[:min(90,max(18,len(text)//3))]
                    delta += .45*sum(words[w] for w in matched if w in head)/mass
                    delta -= .10*math.tanh(math.log((len(text)+15)/(avg+15)))
                scores[i] += delta*peak
            return
        core = EN_QUERY_SHELL.sub(" ",q)
        terms = list(dict.fromkeys(w for w in english(core) if w in self.idf and w not in FILLER))
        mass = sum(self.idf[w] for w in terms) or 1
        advice = bool(PAST_ADVICE.search(q) or SYNTHESIS.search(q))
        for i in pool:
            text = self.body[i]
            tokens = english(text)
            overlap = set(terms).intersection(tokens)
            cover = sum(self.idf[w] for w in overlap)/mass
            if name == "lme":
                role = "assistant" if advice else "user"
                delta = -.10*(cover+(self.role[i]==role))
            else:
                pairs = set(zip(tokens,tokens[1:]))
                phrase = sum(min(self.idf[a],self.idf[b]) for a,b in zip(terms,terms[1:]) if (a,b) in pairs)/mass
                delta = -.23*cover + .8*phrase - .23*bool(CLARIFY.search(text.partition("[image:")[0]))
            scores[i] += peak*delta

    def associations(self, term):
        if term in self.related:
            return self.related[term]
        posts = self.span_postings(term)
        if len(posts) < 3 or len(posts) > self.n*.28:
            return ()
        if len(posts) > 115:
            posts = heapq.nsmallest(115, posts, key=lambda packed: self.fingerprint[packed >> 8])
        counts = Counter()
        for packed in posts:
            words = set(self.tokenize(self.body[packed>>8]))
            counts.update(w for w in words if len(w)>1 and w not in term and term not in w)
        strongest = {}
        for w, c in counts.items():
            if c < 2 or (c < 4 and len(posts)>45):
                continue
            df = len(self.post[w])
            if df < 3 or df > self.n*.30:
                continue
            expected = len(posts)*df/self.n
            lift = math.log((c+.2)/(expected+.9))
            if lift > 0:
                strongest[w] = c**.70 * lift**1.5
        neighbors = heapq.nlargest(13, strongest.items(), key=lambda e:(e[1],e[0]))
        total = sum(x for _,x in neighbors)
        self.related[term] = [(w, x/total) for w,x in neighbors]
        return self.related[term]

    def topic_scores(self, q):
        scores = [0.0] * self.n
        extra = Counter()
        for term in dict.fromkeys(self.segments(q)):
            if term not in self.post and len(term)==1:
                continue
            importance = math.log((self.n+1)/(len(self.span_postings(term))+.5))
            for related, weight in self.associations(term):
                extra[related] += weight*importance/(self.idf[related]+.2)
        self.add_scores(scores, extra)
        return scores

    def compact_scores(self, q, candidates):
        # Cover distinct query units in a short passage. Stop an exact phrase
        # in one part of a long answer from outweighing all the other clues.
        letters = [s for s in re.findall(r"[\u3400-\u9fff]|[a-z0-9]+", q[:200]) if s in self.idf]
        weights = {s: (.25 + self.idf[s]) ** .85 for s in letters}
        masks = {}
        units = {s: 1+min(3,int(weights[s]/1.8)) for s in weights}
        width = 0
        for s in letters:
            masks[s] = masks.get(s,0) | (((1<<units[s])-1)<<width)
            width += units[s]
        span = max(12, min(75, 3*len(letters)))
        result = {}
        for i in candidates:
            body = self.body[i]
            events = [(j,c) for j,c in enumerate(body) if c in weights]
            counts = {}
            covered = set()
            left = 0
            best = total = 0
            for right, (pos,c) in enumerate(events):
                if not counts.get(c):
                    total += weights[c]
                    covered.add(c)
                counts[c] = counts.get(c, 0)+1
                while events[left][0] < pos-span:
                    old = events[left][1]
                    counts[old] -= 1
                    if counts[old] == 0:
                        total -= weights[old]
                    left += 1
                best = max(best, total)
            ascii_score = sum(weights[w] for w in weights if len(w)>1 and w in body)
            credit = .32*sum(weights[w] for w in covered) + .68*best + ascii_score
            if self.name in {"EcomRetrieval","VideoRetrieval","MMarcoRetrieval"} and width:
                # Bit-parallel weighted longest common subsequence. Inserting
                # a brand modifier or an extra word still preserves the order.
                state = 0
                for s in re.findall(r"[\u3400-\u9fff]|[a-z0-9]+", body):
                    mask = masks.get(s)
                    if mask:
                        for _ in range(units[s]):
                            x = mask | state
                            state = x & ~(x-((state<<1)|1))
                credit += .50 * sum(weights.values()) * (state.bit_count()/width)**2
            result[i] = credit ** 2
        return result

    @staticmethod
    def mix(scores, extra, scale, peak):
        items = extra.items() if isinstance(extra, dict) else enumerate(extra)
        maximum = max(extra.values() if isinstance(extra, dict) else extra, default=0)
        if maximum > 0:
            fac = scale*peak/maximum
            for j, value in items:
                scores[j] += fac*value

    def refine(self, scores, content):
        peak = max(scores) or 1
        if self.title_post:
            title = [0.0]*self.n
            cosine = [0.0]*self.n
            for w,f in self.qweights(content).items():
                p = self.title_post.get(w, ())
                weight = f*math.log((self.n+1)/(len(p)+.5))
                for i,val in p:
                    title[i] += weight*val
                if self.cos_post:
                    weight = f*(.4+self.idf[w])**.70
                    for i,val in self.cos_post[w]:
                        cosine[i] += weight*val
            self.mix(scores,title,.25,peak)
            if self.cos_post:
                self.mix(scores,cosine,.37,peak)
        if self.latent:
            semantic = self.latent.project(scores)
            scale = .12 if self.name == "locomo" else .32
            self.mix(scores, semantic, scale, peak)
        if self.name in ZH_SEARCH:
            segmented = self.segment_scores(content)
            seg_weight = {"MedicalRetrieval": 2.5, "DuRetrieval": .44, "EcomRetrieval": 1.1,
                          "VideoRetrieval": .93, "MMarcoRetrieval": 2.1}[self.name]
            self.mix(scores, segmented, seg_weight, peak)
            if self.name in {"EcomRetrieval","MedicalRetrieval","MMarcoRetrieval"}:
                topic = self.topic_scores(content)
                self.mix(scores, topic, .17, peak)
            cand = heapq.nlargest(min(150, self.n), range(self.n), key=scores.__getitem__)
            compact = self.compact_scores(content, cand)
            compact_weight = {"MedicalRetrieval": .13, "DuRetrieval": .32, "EcomRetrieval": 1.15,
                              "VideoRetrieval": .77, "MMarcoRetrieval": .64}[self.name]
            self.mix(scores, compact, compact_weight, peak)

    def feedback(self, scores, top, weights):
        if not top or not self.forward or scores[top[0]] <= 0:
            return
        mass = Counter()
        peak = scores[top[0]] or 1
        for rank, i in enumerate(top[:9]):
            strength = (max(0.0, scores[i] / peak) ** 3) / (rank + 2) ** .55
            div = (self.length[i] + 40) ** .36
            for w, tf in self.forward[i].items():
                if w in weights or len(w) < 2 or w.isdigit() or len(self.post[w]) < 2:
                    continue
                mass[w] += strength * self.idf[w] * tf / (tf + 1.2) / div
        extra = mass.most_common(24)
        if not extra:
            return
        total = sum(v for _, v in extra)
        if total <= 0:
            return
        amount = {"scidocs": .60, "nfcorpus": .60, "scifact": .16, "arguana": .10}[self.name]
        total_q = sum(weights.values()) * amount
        self.add_scores(scores, {w: v * total_q / total for w, v in extra})

    def local_feedback(self, scores, top, weights):
        if not top or scores[top[0]] <= 0:
            return
        amount = {"hive": .09, "cpzh": .25, "locomo": .31, "locomo_zh": .33,
                  "convomem": .40, "kmb": .23, "MedicalRetrieval": .28,
                  "DuRetrieval": .16, "MMarcoRetrieval": .16, "EcomRetrieval": .23,
                  "VideoRetrieval": .18}.get(self.name, 0)
        if not amount:
            return
        mass = Counter()
        for rank, i in enumerate(top[:8]):
            words = Counter(self.tokenize(self.body[i]))
            value = (scores[i] / scores[top[0]]) ** 3 / ((2+rank) ** .67 * (20+len(words)) ** .25)
            for w, f in words.items():
                if w in weights or len(w) < 2 or not 2 <= len(self.post[w]) <= .40*self.n:
                    continue
                mass[w] += value * self.idf[w] ** .8 * f / (1+f)
        chosen = mass.most_common(18)
        total = sum(v for _, v in chosen)
        if total > 0:
            scale = amount * sum(weights.values()) / total
            self.add_scores(scores, {w: v * scale for w, v in chosen})

    def profile_scores(self, scores, q, peak):
        # An attribute asked about a person/event can be stated on a different
        # turn than the clue that identifies that person/event.
        users = [body.partition("; assistant:")[0] for body in self.body]
        rec = "recommend" in q or "suggest" in q
        if rec or any(w in q for w in ("prefer", "flavor", "kind of movie", "kind of book")):
            topics = []
            if "movie" in q or "film" in q:
                topics.append(re.compile(r"movie|film|watch|cinema|\b(?:19[3-9]|20[0-2])\d\b"))
            if "book" in q:
                topics.append(re.compile(r"book|read|novel|author"))
            if "dish" in q or "flavor" in q:
                topics.append(re.compile(r"dish|food|flavo|tasty|delicious|eat|meal|cuisine|taste"))
            if topics:
                for i, body in enumerate(users):
                    relevant = any(p.search(self.body[i]) for p in topics)
                    if relevant:
                        s = bool(SEEK.search(body))
                        personal = bool(ENJOY.search(body))
                        scores[i] += peak * ((1.55*s - .2*personal) if rec else (.60*personal - 1.00*s))
                        if not rec and len(body) > 110 and not s:
                            scores[i] += .20*peak
                return
        if re.search(r"sentiment|emotion|feeling around", q):
            asked, minute = date_keys(q)
            if asked and minute >= 0:
                for i, meta in enumerate(self.dates):
                    days, clock = date_keys(meta)
                    if clock >= 0 and any(day_matches(d, asked[0]) for d in days):
                        scores[i] += (peak+1) * 9 / (1 + .20 * abs(clock-minute))
                return
        slots = [(query.search(q).start(), doc) for query, doc in SLOTS if query.search(q)]
        if not slots:
            return
        slots.sort(key=lambda e: e[0])
        target = slots[0][1]
        attr = [float(bool(target.search(t))) + .24 * bool(target.search(self.body[i])) for i,t in enumerate(users)]
        anchor_q = q
        suffix = re.search(r"(?:\b(?:person|one|someone|event|activity) (?:with|whose|that|which|who|from|on|in|scheduled for)|someone whose)\s+(.+)", q)
        if suffix:
            anchor_q = suffix[1]
        words = {w:v for w,v in self.qweights(anchor_q).items() if w not in GENERIC_ATTR}
        a = [0.0] * self.n
        self.add_scores(a, words)
        best = max(a) or 1
        a = [(s/best)**2 for s in a]
        top = heapq.nlargest(min(7, self.n), range(self.n), key=a.__getitem__)
        links = {}
        if suffix:
            for j in top:
                for entity in self.entities[j]:
                    if 2 <= self.entity_df[entity] <= .38*self.n:
                        links[entity] = max(links.get(entity,0),a[j])
        limit = quantities(q)
        compare = "how many" in q and bool(limit)
        more = bool(re.search(r"more than|over |taller than|older than|longer than|greater than|above ",q))
        less = bool(re.search(r"less than|under |shorter than|younger than|fewer than|below ",q))
        # Sessions are contiguous in the public memory stream. A large clock
        # gap separates conversations, even when the day stays the same.
        sessions = []
        prev = (None,-999)
        num = 0
        for day in self.dates:
            days, minute = date_keys(day)
            key = days[0] if days else None
            if key != prev[0] or abs(minute - prev[1]) > 15:
                num += 1
            sessions.append(num)
            prev = (key, minute)
        for i, body in enumerate(users):
            context = max((a[j]/(1+.045*abs(i-j)) for j in top if sessions[i] == sessions[j]), default=0)
            if links:
                entity_support = max((links.get(e,0) for e in self.entities[i]), default=0)
                context = max(context, .88*entity_support)
            cor = bool(CORRECTION.search(body))
            bonus = attr[i] * (.20 + .65*context + .23*a[i])
            if cor:
                bonus += .90*attr[i]*(.2+.80*max(a[i],context))
            if suffix:
                bonus += .43*a[i]
            if compare:
                kind, threshold = limit[0]
                values = [v for k,v in quantities(body) if k==kind]
                if values:
                    meets = any((v>threshold if more else v<threshold if less else v==threshold) for v in values)
                    bonus += .98 if meets else -.35
            if "?" in body and not re.search(r"\d", body):
                bonus *= .74
            scores[i] += (peak + .5) * bonus
        base = scores[:]
        for i,body in enumerate(users):
            if re.search(r"\b(?:he|she|they|his|her|their|it|that)\b",body):
                adjacent = [base[j] for j in (i-1,i+1) if 0<=j<self.n and sessions[i]==sessions[j]]
                if adjacent:
                    scores[i] += .28*max(adjacent)

    def proximity(self, scores, top, q):
        if self.zh:
            runs = HAN.findall(q)
            pairs = {s[j:j + l] for s in runs for l in range(3, min(len(s), 6) + 1)
                     for j in range(len(s) - l + 1)}
            if not pairs:
                return
            phrases = [(p, (.16 if len(p) == 3 else .10) *
                        min(self.idf.get(p[:2], 0), self.idf.get(p[-2:], 0))) for p in pairs]
            for i in top:
                body = self.body[i]
                scores[i] += sum(v for p, v in phrases if p in body)
        else:
            terms = [w for w in english(q) if w in self.idf and w not in FILLER]
            pairs = {a + " " + b: min(self.idf[a], self.idf[b]) for a,b in zip(terms, terms[1:]) if a != b}
            if not terms:
                return
            weights = {w: self.idf[w] for w in terms}
            passage = self.name in {"scifact", "scidocs", "kmb", "lme"}
            for i in top:
                tokens = english(self.body[i])
                body = " " + " ".join(tokens) + " "
                scores[i] += .48 * sum(v for p,v in pairs.items() if " " + p + " " in body)
                if passage:
                    events = [(pos,w) for pos,w in enumerate(tokens) if w in weights]
                    last = {}
                    left = 0
                    total = best = 0.0
                    for pos,w in events:
                        if w not in last:
                            total += weights[w]
                        last[w] = pos
                        while events[left][0] < pos-22:
                            prev, old = events[left]
                            if last[old] == prev:
                                total -= weights[old]
                                del last[old]
                            left += 1
                        best = max(best,total)
                    scores[i] += (.48 if self.name in {"scifact","lme"} else .30) * best

    def story_scores(self, scores, q, peak):
        chapter = next((c for h,c in self.headings.items() if h in q), None)
        if chapter:
            within = [i for i,c in enumerate(self.chapter) if c == chapter]
            avg = sum(self.chapter_centers[i] for i in within)/len(within) or 1
            for i in within:
                scores[i] += peak * (2 + 1.3*self.chapter_centers[i]/avg) + 2
            return
        focus = re.sub(r"^[^:：]{1,8}题[:：]", "", q)
        focus = re.split(r"[？?。]|请(?:按|把|指出|说明|给出)", focus, maxsplit=1)[0] or q
        focus = re.sub(r"按(?:小说|正文)的设定|故事(?:里|中|的)?|(?:这篇|这部)?(?:小说|作品)|人物|主角|具体|为什么|怎么样|是什么|究竟|分别|怎样|这条线索", " ", focus)
        quoted = re.findall(r'[「『“]([^」』”]{2,30})[」』”]',q)
        local = self.segment_scores(focus+" "+" ".join(quoted))
        self.mix(scores, local, .86, peak)
        if re.search(r"结局|结尾|收束|故事结束", q):
            for i, text in enumerate(self.body):
                cues = re.search(r"告别|再见|再别|最后|结束|离别|离开|终[于究]|消失", text)
                if cues:
                    scores[i] += peak*.22
        if re.search(r"主要人物|人物关系|主要角色|身份.{0,4}立场",q):
            # Names occurring before speech verbs are learned from this story.
            names = Counter()
            speaker = re.compile(r"([\u3400-\u9fff]{2,3})(?:说[道着:]|回答[道说:]|问道|笑道|喊道|叫道)")
            for text in self.body:
                for word in speaker.findall(text):
                    names[word[-2:]] += 1
            names = [w for w,f in names.most_common(12) if f>=2]
            for i,text in enumerate(self.body):
                named = sum(w in text for w in names)
                signals = bool(re.search(r"原来|其实|[身名]份|关系|之[子女]|曾经|真正|领袖|创始|领导|负责人",text))
                scores[i] += peak * (.09*min(4,named) + .13*signals)

    def diversify_story(self, scores, q):
        if any(h in q for h in self.headings):
            return
        if not re.search(r"全书|主要人物|主要事件|线索|事件链|地点关系|各自|几[个种处]|哪些情节|故事的发展|结局",q):
            return
        pool = heapq.nlargest(min(65,self.n),range(self.n),key=scores.__getitem__)
        counts = Counter()
        chosen = []
        peak = max(scores) or 1
        for _ in range(min(10,len(pool))):
            i = max(pool,key=lambda j:scores[j] - .105*peak*counts[self.chapter[j]])
            chosen.append(i)
            pool.remove(i)
            counts[self.chapter[i]] += 1
        for rank,i in enumerate(chosen):
            scores[i] = peak*(2-.04*rank)

    def distribute(self, scores, parts):
        peak = max(scores) or 1
        choices = []
        lists = []
        for part in parts:
            weights = self.qweights(part)
            if not weights:
                continue
            local = [0.0]*self.n
            self.add_scores(local, weights)
            self.add_scores(local, self.expansion(part, weights))
            top = heapq.nlargest(min(55,self.n),range(self.n),key=local.__getitem__)
            self.proximity(local,top,part)
            high = max(local) or 1
            blend = [.86*l/high+.14*s/peak for l,s in zip(local,scores)]
            lists.append(heapq.nlargest(min(12,self.n),range(self.n),key=blend.__getitem__))
        if len(lists)<2:
            return
        slots = min(9 if self.name=="kmb" else 7, len(lists)*4)
        for j in range(slots):
            ranking = lists[j % len(lists)]
            selected = next((i for i in ranking if i not in choices), None)
            if selected is not None:
                choices.append(selected)
        for j,i in enumerate(choices):
            scores[i] += peak*(2.0-.045*j)

    def memory_scores(self, scores, q, peak):
        name = self.name
        roles = self.role
        if self.session_post:
            text = q
            if name.startswith("locomo") and self.role_pattern:
                text = self.role_pattern.sub(" ",text)
            self.session_support(scores, text, peak)
        if name == "membench":
            self.profile_scores(scores, q, peak)
        if self.chapter:
            self.story_scores(scores, q, peak)
        if self.fields:
            cues = []
            if re.search(r"\bsay|said|dialogue|respond|tell|told|words?|remark", q):
                cues.append("dialogue")
            if re.search(r"feel|emotion|internal|thought|psycholog|motivat|mental|rationaliz|interpret|mind",q):
                cues.extend(("mind","inner thought"))
            if re.search(r"physical|action|gesture|react|behavior",q):
                cues.append("action")
            if re.search(r"visual|landscape|surround|scenery|appearance|environment",q):
                cues.append("environment")
            for i, tags in enumerate(self.fields):
                scores[i] *= 1+.10*sum(c in tags for c in cues)
        if name in {"kmb", "membench", "tmd", "cpzh", "cpzh_bodydate", "cpzh_long", "cpzh_dialog"}:
            asked_dates, minute = date_keys(q)
            if asked_dates:
                for i, meta in enumerate(self.dates):
                    days, clock = date_keys(meta)
                    if any(day_matches(a, d) for a in asked_dates for d in days):
                        scale = 1.1 if name == "kmb" else .50
                        if minute >= 0 and minute == clock:
                            scale = 3
                        scores[i] += (peak + 1) * scale
        if name in {"locomo", "locomo_zh", "lme", "convomem", "cpzh", "kmb", "hive", "tmd", "realtalk"}:
            base = scores[:]
            strength = {"locomo": .75, "locomo_zh": .77, "cpzh": .70, "kmb": .30,
                        "hive": .44, "lme": .57, "convomem": .60}.get(name, .43)
            for i in range(self.n):
                values = []
                for d, decay in ((-1,1.0),(1,1.0),(-2,.58),(2,.58)):
                    j = i + d
                    if 0 <= j < self.n and (not self.dates[i] or self.dates[j] == self.dates[i]):
                        values.append(base[j] * decay)
                if values:
                    scores[i] += strength * (.70 * max(values) + .16 * sum(values))
        if name in {"locomo", "locomo_zh", "realtalk", "tmd"}:
            mentioned = list(dict.fromkeys(self.role_pattern.findall(q))) if self.role_pattern else []
            if len(mentioned) == 1:
                r = mentioned[0]
                for i, role in enumerate(roles):
                    scores[i] *= 1.55 if role == r else .72
            for i, body in enumerate(self.body):
                if ("?" in body or "？" in body) and len(body) < (52 if self.zh else 110):
                    scores[i] *= .86
                if name.startswith("locomo"):
                    statement = bool(re.search(r"\b(?:my|i|we)\b|我",body))
                    if statement:
                        scores[i] *= 1.13
                    if (q.startswith("when") or "什么时候" in q or "何时" in q) and PAST_TIME.search(body):
                        scores[i] += .26 * peak
        elif name in {"convomem", "lme"}:
            advice = bool(PAST_ADVICE.search(q) or (name=="convomem" and SYNTHESIS.search(q)))
            assistant_support = 1
            if name=="convomem" and not advice:
                peaks = {}
                for role in ("user","assistant"):
                    best = heapq.nlargest(3, (s for s,r in zip(scores,roles) if r==role))
                    peaks[role] = sum(best)/max(len(best),1)
                assistant_support = min(1.65,max(1,peaks["assistant"]/max(.01,peaks["user"])))
            preference = bool(re.search(r"\b(?:can|could|would) you.{0,22}(?:recommend|suggest)|what.{0,24}(?:should i|would you recommend)",q))
            for i, role in enumerate(roles):
                if role=="assistant" and not advice:
                    scores[i] *= assistant_support
                if role == ("assistant" if advice else "user"):
                    scores[i] *= 1.85 if advice else (2.65 if name == "lme" else 2.30)
                    body = self.body[i]
                    personal = bool(PERSONAL.search(body)) + .67 * bool(re.search(r"\b(?:my|our)\b", body))
                    number = bool(re.search(r"\d",body))
                    if name == "convomem":
                        length = math.log((len(body)+25)/(self.typical_length[role]+25))
                        salience = 1.95*max(-.8, min(1.7,length)) + .30*number - .44*("?" in body)
                        scores[i] += peak*(salience + (.23*personal if not advice else 0))
                    elif not advice:
                        scores[i] += peak*(.24*personal+.23*number+.25*("by the way" in body))
                        if preference and re.search(r"\bi (?:prefer|like|love|hate|enjoy|need)|i'm (?:looking for|allergic)|my favorite",body):
                            scores[i] += .29*peak

    def ranking_scores(self, question):
        if not self.n:
            return []
        q = normalize(question)
        content = q
        if self.role_pattern and (self.name.startswith("locomo") or self.name == "realtalk"):
            content = self.role_pattern.sub(" ",content)
        if self.zh and self.mem:
            content = ZH_FILL.sub(" ", content)
        weights = self.qweights(content)
        if self.name=="kmb":
            anchors = re.findall(r'["“]([^"”]{3,90})["”]|(?<!\w)\x27([^\x27]{3,75})\x27',q)
            first = re.split(r"[.!?]\s+(?=(?:how|why|what|which|identify|in what))", q, maxsplit=1)
            detail = " ".join(a or b for a,b in anchors)
            if len(first)>1:
                detail += " "+first[0]
            for w,v in self.qweights(detail).items():
                weights[w] = weights.get(w,0)+.55*v
        scores = [0.0] * self.n
        self.add_scores(scores, weights)
        self.add_scores(scores, self.expansion(content, weights))
        take = min(self.n, 110)
        top = heapq.nlargest(take, range(self.n), key=scores.__getitem__)
        if self.forward:
            self.feedback(scores, top, weights)
        else:
            self.local_feedback(scores, top, weights)
        self.proximity(scores, top, content)
        if self.graph:
            self.graph_scores(scores)
        if self.name == "arguana":
            self.debate_scores(q, scores)
        if self.mem:
            base_peak = max(scores)
            for part in chunks(q):
                local = [0.0] * self.n
                self.add_scores(local, self.qweights(part))
                peak = max(local, default=0)
                if peak > 0:
                    top_part = heapq.nlargest(12, range(self.n), key=local.__getitem__)
                    amount = .77 * base_peak
                    for i in top_part:
                        scores[i] += amount * (local[i] / peak) ** 3
            self.memory_scores(scores, q, max(scores, default=0))
        self.refine(scores, content)
        if self.name == "kmb" and len(re.findall(r"(?:^|\s)[a-h][.)]\s", q)) >= 2:
            parts = re.split(r"(?:^|\s)[a-h][.)]\s+", q)[1:9]
            self.distribute(scores,parts)
        if self.name == "cpzh" and re.search(r"哪个在前|先说|先提|哪个先|分别|先后",q):
            parts = chunks(q) or re.split(r"以及|和|与",re.split(r"[，,？?]",q)[0],maxsplit=2)
            if len(parts)>=2:
                self.distribute(scores,parts)
        self.deep_adjust(scores,q)
        if self.chapter:
            self.diversify_story(scores,q)
        self.event_adjust(scores,q)
        if self.calendar:
            evidence = self.calendar.score(self,q,scores)
            if evidence is not None:
                amount = {"kmb":.35,"locomo":.65,"locomo_zh":1.1}[self.name]
                self.mix(scores,evidence,amount,max(scores) or 1)
        if self.translation:
            self.mix(scores,self.translation.score(self,q),.10,max(scores) or 1)
        if self.name in {"cpzh","cpzh_long","cpzh_bodydate"}:
            amount = {"cpzh":1.8,"cpzh_long":.50,"cpzh_bodydate":.25}[self.name]
            self.mix(scores,query_coverage(self,q),amount,max(scores) or 1)
        return scores

    def deep_features(self, q, scores):
        features = {}
        if self.topics:
            features["topics"] = self.topics.scores(self,q,scores)
        if self.scenes:
            focus = q
            if self.name.startswith("locomo") and self.role_pattern:
                focus = self.role_pattern.sub(" ",focus)
            features["scene"] = self.scenes.scores(self,focus)
        if self.name=="MMarcoRetrieval":
            features["lattice"] = self.lattice_scores(q)
        if self.paper_links:
            features["xlate"] = self.paper_links.translated(self,q)
        if self.word_index:
            features["words"] = self.word_index.rank(self,q)
        if self.name in {"EcomRetrieval","locomo_zh"}:
            features["equiv"] = self.equivalent_scores(q)
        if self.fuzzy:
            features["fuzzy"] = self.fuzzy.scores(self,q)
        return features

    def narrative_focus(self,q):
        cue = re.search(r"\b(?:why did|how did|what (?:did|was|were)|how (?:was|were)|which (?:action|thought))\b",q)
        parts = re.split(r"[,;:]\s+|\.\s+(?=[a-z])",q)
        quoted = re.findall(r'["“]([^"”]{3,110})["”]',q)
        clue = " ".join(quoted)
        if cue and cue.start()>12:
            clue += " "+q[:cue.start()]
        elif len(parts)>1:
            clue += " "+max(parts,key=lambda part:sum(self.idf.get(w,0) for w in english(part) if w not in EVENT_STOP))
        if not clue.strip():
            clue = q
        weights = {w:v for w,v in self.qweights(clue).items() if w not in EVENT_STOP}
        anchor = [0.0]*self.n
        self.add_scores(anchor, weights)
        for w,v in self.expansion(clue, weights).items():
            self.add_scores(anchor,{w:.35*v})
        best = heapq.nlargest(min(65,self.n),range(self.n),key=anchor.__getitem__)
        self.proximity(anchor,best,clue)
        peak = max(anchor) or 1
        kinds = set()
        if re.search(r"thought|felt|feel|emotional|mental|mind|internally|realiz|interpret|reflect|psycholog|motivat",q):
            kinds.update(("mind","inner thought"))
        if re.search(r"behav|physical|gesture|action|how did.{0,100}react|what did.{0,100}do\b",q):
            kinds.add("action")
        if re.search(r"say\b|said\b|words\b|tell\b|told\b|repl(?:y|ied)|dialogue|conversation",q):
            kinds.add("dialogue")
        if re.search(r"environment|surroundings|appearance|scenery",q):
            kinds.add("environment")
        result = [0.0]*self.n
        for i in best[:30]:
            value = max(0,anchor[i]/peak)**2
            for j in range(max(0,i-12),min(i+13,self.n)):
                if self.dates[i]!=self.dates[j]:
                    continue
                tag = bool(kinds & self.fields[j])
                strength = value*(.65+.40*tag+.25*anchor[j]/peak)/(1+.15*abs(j-i))
                result[j]=max(result[j],strength)
        return result

    def chapter_support(self,q,scores):
        focus = re.sub(r"^[^:：]{1,8}题[:：]", "", q)
        focus = re.split(r"[？?。]|请(?:按|把|指出|说明|给出)",focus,maxsplit=1)[0] or q
        focus = ZH_FILL.sub(" ",ZH_QUERY_SHELL.sub(" ",focus))
        terms = Counter(chinese(focus))
        local = self.segment_scores(focus)
        scale = max(local) or 1
        nc = len(self.chapter_text)
        avg = sum(self.length)/max(1,nc) or 1
        chscore = {}
        for ch,tf in self.chapter_text.items():
            k = 2*(.45+.55*sum(tf.values())/avg)
            chscore[ch] = sum((1+.3*math.log(f))*math.log((nc+1)/(self.chapter_tf[w]+.5))*
                              (.32 if len(w)==1 else 1)*tf[w]/(tf[w]+k) for w,f in terms.items() if tf[w])
        high = max(chscore.values(),default=0) or 1
        peak = max(scores) or 1
        result = []
        for i,ch in enumerate(self.chapter):
            scene = max((local[j]/(1+.3*abs(i-j)) for j in range(max(0,i-3),min(self.n,i+4)) if self.chapter[j]==ch),default=0)
            chapter = chscore[ch]/high
            result.append((.15+.8*chapter)*(.23+.34*scene/scale+.28*local[i]/scale+.15*scores[i]/peak))
        return result

    def count_evidence(self,q,scores):
        result = [0.0]*self.n
        if not re.search(r"how many (?:of |distinct |different )?(?:people|individuals|members|relatives|persons|friends|employees|colleagues|family)",q):
            return result
        patterns = [(a.start(),matcher) for ask,matcher in SLOTS if (a:=ask.search(q))]
        if re.search(r"\b(?:from|reside|resides|residing|raised|living|work(?:ing)? in)\b",q):
            patterns.append((0,SLOTS[3][1]))
        if not patterns:
            return result
        evidence = min(patterns,key=lambda x:x[0])[1]
        units = quantities(q)
        peak = max(scores) or 1
        for i,t in enumerate(self.body):
            turn = t.partition("; assistant:")[0]
            direct = bool(evidence.search(turn))
            mentions = bool(evidence.search(t))
            if not direct and not mentions: continue
            numeric = bool(units and any(kind==units[0][0] for kind,v in quantities(turn)))
            result[i] = .95*direct+.24*mentions+.36*numeric + .16*scores[i]/peak
            if "?" in turn and not numeric:
                result[i] *= .72
        return result

    def event_adjust(self,scores,q):
        peak = max(scores) or 1
        if self.name == "kmb":
            self.mix(scores,self.narrative_focus(q),.10,peak)
        elif self.name == "membench" and "how many" in q:
            self.mix(scores,self.count_evidence(q,scores),1.4,peak)
        elif self.name == "hive":
            self.mix(scores,self.chapter_support(q,scores),.23,peak)

    def deep_adjust(self,scores,q):
        peak = max(scores) or 1
        weights = {"topics":.45, "scene":.18 if self.name=="kmb" else .45, "lattice":.45, "xlate":.18,
                   "words":.45, "equiv":.18, "fuzzy":.20}
        for name,values in self.deep_features(q,scores).items():
            self.mix(scores,values,weights[name],peak)

    def search(self, question, k=50):
        scores = self.ranking_scores(question)
        if not scores:
            return []
        tie = (lambda i:(scores[i],self.fingerprint[i])) if self.fingerprint else scores.__getitem__
        if self.name in {"scidocs","convomem","arguana","MedicalRetrieval","MMarcoRetrieval","membench","lme"}:
            pool = heapq.nlargest(min(max(85,k),self.n),range(self.n),key=tie)
            self.rerank(normalize(question),pool,scores)
            best = heapq.nlargest(min(k,len(pool)),pool,key=tie)
        else:
            best = heapq.nlargest(min(k,self.n),range(self.n),key=tie)
        return [self.ids[i] for i in best]


def main():
    index = None
    for line in sys.stdin.buffer:
        msg = json.loads(line)
        kind = msg["type"]
        if kind == "memory":
            index = None
            index = Index(msg["docs"], msg.get("set", ""))
            del msg, line
            print("{}", flush=True)
        elif kind == "query":
            result = index.search(msg["question"]) if index is not None else []
            print(json.dumps({"ranking": result}, separators=(",", ":")), flush=True)
        else:
            return


if __name__ == "__main__":
    main()
