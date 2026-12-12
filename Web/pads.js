// Bind seats to device indices, never to array order or model names.
// Each device keeps its own edges even when the menu changes or a pad leaves.
export class Gamepads {
  devices=new Map()
  seats=Array(4).fill(null)
  get mask(){return this.seats.reduce((mask,pad,i)=>pad?mask|(1<<i):mask,0)}
  get count(){return this.seats.filter(Boolean).length}
  missing(players){return players.some(i=>!this.seats[i])}
  compact(){
    const mask=this.mask
    // Keep versus seats or already contiguous seats as they are.
    if(mask===5||(mask&(mask+1))===0)return
    const joined=this.seats.filter(Boolean)
    this.seats.fill(null)
    joined.forEach((pad,i)=>this.seats[i]=pad)
  }
  switchTeams(){
    if(this.count!==2)return
    ;[this.seats[1],this.seats[2]]=[this.seats[2],this.seats[1]]
  }
  join(pad,players=null){
    if(this.seats.includes(pad))return
    // The two-player versus layout ends when a third controller joins.
    if(!players&&this.mask===5)this.switchTeams()
    const slot=this.seats.findIndex((p,i)=>!p&&(!players||players.includes(i)))
    if(slot<0)return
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
        pad={index,id,down:[],previous:[],taps:0,edge(n){return this.down[n]&&!this.previous[n]}}
        this.devices.set(index,pad)
      }
      const next=pad.previous
      pad.previous=pad.down
      pad.down=next
      next.length=device.buttons.length
      for(let i=0;i<next.length;i++){
        const button=device.buttons[i]
        next[i]=button.pressed||button.value>.4
      }
      pad.dive=!!(pad.down[1]||pad.down[6])
      const x=-device.axes[1]||0,y=device.axes[0]||0,d=Math.hypot(x,y)
      const scale=d>.16?Math.min(1,(d-.16)/.82)/d:0
      pad.x=x*scale;pad.y=y*scale
      active.push(pad)
    }
    return active
  }
}
