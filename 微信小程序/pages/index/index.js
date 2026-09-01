// index.js
const app = getApp()

Page({
  data: {
    uid: "4ae22719b5fb48c2ad2de96371ac3386", // 巴法云用户密钥（与STM32/PC端一致）
    chargetopic: "car", // 传输主题
    device_status: "离线",
    temp: "",
    perstat: "", // 驾驶状态
    baojing: "", // 报警状态
    l9stat: "", // 震动状态
    dataTime: "",
    lastVibrateTime: 0,
    isVibrating: false,
  },

  onLoad() {
    this.getOnline()
    this.getcharge()
    setInterval(this.getcharge, 1000)
    setInterval(this.getOnline, 1000)
  },

  getOnline() {
    var that = this
    wx.request({
      url: 'https://api.bemfa.com/api/device/v1/status/?',
      data: {
        uid: that.data.uid,
        topic: that.data.chargetopic,
      },
      header: {
        'content-type': "application/x-www-form-urlencoded"
      },
      success(res) {
        that.setData({
          device_status: res.data.status === "online" ? "在线" : "离线"
        })
      }
    })
  },

  getcharge() {
    var that = this
    wx.request({
      url: 'https://api.bemfa.com/api/device/v1/data/1/get/',
      data: {
        uid: that.data.uid,
        topic: that.data.chargetopic,
        num: 1
      },
      header: {
        'content-type': "application/x-www-form-urlencoded"
      },
      success(res) {
        if (res.data.msg && res.data.msg.indexOf("#") !== -1) {
          var all_data_arr = res.data.msg.split("#");

          let perstatText = "正常"
          if (all_data_arr[1] == 1) {
            perstatText = "疲劳驾驶"
            const now = Date.now()
            if (now - that.data.lastVibrateTime > 10000 && !that.data.isVibrating) {
              that.setData({ isVibrating: true })
              that.vibrateFor5Seconds()
              that.setData({ lastVibrateTime: now })
            }
          }

          let baojingText = all_data_arr[2] == 0 ? "未报警" : "已报警"
          let l9statText = all_data_arr[3] == 0 ? "未震动" : "震动中"

          that.setData({
            perstat: perstatText,
            baojing: baojingText,
            l9stat: l9statText,
            temp: all_data_arr[4] || "",
            dataTime: res.data.time
          })
        }
      }
    })
  },

  vibrateFor5Seconds() {
    const that = this
    const totalDuration = 5000
    const interval = 100
    let elapsed = 0

    const vibrateLoop = () => {
      if (elapsed >= totalDuration) {
        that.setData({ isVibrating: false })
        return
      }
      wx.vibrateShort()
      elapsed += interval
      setTimeout(vibrateLoop, interval)
    }

    vibrateLoop()
  },

  LedSendMsg(msg) {
    wx.request({
      url: 'https://api.bemfa.com/api/device/v1/data/1/push/get/?',
      data: {
        uid: this.data.uid,
        topic: this.data.chargetopic,
        msg: msg
      },
      header: {
        'content-type': "application/x-www-form-urlencoded"
      },
      success(res) { }
    })
  },
})
