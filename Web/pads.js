// Bind seats to device indices, never to array order or model names.
// Each device keeps its own edges even when the menu changes or a pad leaves.
export class Gamepads {
  devices=new Map()
  seats=Array(4).fill(null)
  get ready(){return this.seats.every(Boolean)}
  join(pad){
    const slot=this.seats.indexOf(null)
    if(slot<0||this.seats.includes(pad))return
    this.seats[slot]=pad
  }
  remove(index){
    const pad=this.devices.get(index)
    if(!pad)return
    const slot=this.seats.indexOf(pad)
    if(slot>=0)this.seats[slot]=null
    this.devices.delete(index)
  }
  poll(list){
    for(const [index,pad] of this.devices){
      if(!list[index]?.connected||list[index].id!==pad.id)this.remove(index)
    }
    const active=[]
    for(let index=0;index<list.length;index++){
      const device=list[index]
      if(!device?.connected)continue
      const {id}=device
      let pad=this.devices.get(index)
      if(!pad){
        pad={index,id,down:[],taps:0,edge(n){return this.down[n]&&!this.previous[n]}}
        this.devices.set(index,pad)
      }
      pad.previous=pad.down
      pad.down=device.buttons.map(q=>q.pressed||q.value>.4)
      pad.dive=!!(pad.down[1]||pad.down[6])
      const x=-device.axes[1]||0,y=device.axes[0]||0,d=Math.hypot(x,y)
      const scale=d>.16?Math.min(1,(d-.16)/.82)/d:0
      pad.x=x*scale;pad.y=y*scale
      active.push(pad)
    }
    return active
  }
}
