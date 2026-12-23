import {helm} from './helm.js'
import {api,finish} from './mesh.js'
import {athletics} from './athletics.js'
import {buildings} from './buildings.js'
import {land} from './land.js'
export function campus(){buildings();land();athletics(api);helm();return finish()}
