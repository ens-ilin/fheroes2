// Fit handwritten strokes to a convex shield before the game's pixel rasterization.
// To change the letters, edit flat.pen then run "node curve.cjs".
const fs = require('node:fs');
const path = require('node:path');
const local = name => path.join(__dirname, name);
function bend(line) {
    if (!line || line.startsWith('#')) return line;
    const values = line.trim().split(/\s+/).map(Number);
    const points = [];
    function add(x,y,radius) {
        const upper = y < 50;
        const t = (y-(upper ? 37.7 : 64))/10;
        const u = (x-40)/(upper ? 28 : 25);
        const edge = u*u;
        const X = 40 + (x-40)*((upper ? .892 : .932) - (upper ? .055 : .068)*edge - (upper ? .025 : .048)*t);
        const Y = (upper ? 38.7 : 65) + (upper ? 8.65 : 8.75)*t
                  - ((upper ? 3.1 : 3.8) + (upper ? .6 : .7)*t)*edge;
        const R = radius*(upper ? .867 : .935)*(1-.05*edge);
        points.push([X,Y,R].map(v=>v.toFixed(2)).join(' '));
    }
    for (let i=0; i<values.length; i+=3) {
        const [x,y,r] = values.slice(i,i+3);
        if(i>0) {
            const [a,b,c] = values.slice(i-3,i);
            const count = Math.ceil(Math.hypot(x-a,y-b)/3);
            for(let j=1; j<count; ++j) add(a+(x-a)*j/count,b+(y-b)*j/count,c+(r-c)*j/count);
        }
        add(x,y,r);
    }
    return points.join('  ');
}
const text = fs.readFileSync(local('flat.pen'),'utf8').trim().split(/\r?\n/).map(bend).join('\n')+'\r\n';
fs.writeFileSync(local('ru-newgame.pen'), text, 'ascii');
