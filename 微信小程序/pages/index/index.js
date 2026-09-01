// index.js
const app = getApp()

Page({
  data: {
    uid: "451a7be4d10e4f0ca7ccc1e0ff8b666d", // 巴法云用户密钥
    chargetopic: "car", // 传输主题
    device_status: "离线",
    perstat: "", // 驾驶状态
    baojing: "", // 报警状态
    l9stat: "", // 震动状态
    temp: "", // 车内温度
    dataTime: "", // 数据上传时间
    lastVibrateTime: 0, // 记录上次震动时间
    isVibrating: false, // 标记是否正在震动中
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
        if (res.data.msg.indexOf("#") !== -1) {
          var all_data_arr = res.data.msg.split("#");
          console.log(all_data_arr)

          // 驾驶状态判断
          let perstatText = "正常"
          if (all_data_arr[1] == 1) {
            perstatText = "疲劳驾驶"
            // 震动逻辑：检测到疲劳驾驶且不在震动中，触发5秒震动
            const now = Date.now()
            if (now - that.data.lastVibrateTime > 10000 && !that.data.isVibrating) {
              that.setData({ isVibrating: true })
              that.vibrateFor5Seconds()
              that.setData({ lastVibrateTime: now })
            }
          }

          // 报警状态判断
          let baojingText = all_data_arr[2] == 0 ? "未报警" : "已报警"
          // 震动状态判断
          let l9statText = all_data_arr[3] == 0 ? "未震动" : "震动中"

          // 更新页面数据
          that.setData({
            perstat: perstatText,
            baojing: baojingText,
            l9stat: l9statText,
            temp: all_data_arr[4],
            dataTime: res.data.time
          })
        }
      }
    })
  },

  // 持续5秒的震动函数（通过循环短震动实现）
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
    console.log("开始5秒震动提醒")
  },
})
