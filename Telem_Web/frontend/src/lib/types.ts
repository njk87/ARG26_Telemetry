export type TelemInfo = {
    telem_type: string,
    timestamp: number,
    value: Array<number>
}

export type MapInfo = {
    map_name: string,
    lattitude_tr_corner: number,
    lattitude_width: number,
    longitude_tr_corner: number,
    longitude_height: number,
}

const BACKEND_ROUTE = ""
export {BACKEND_ROUTE}