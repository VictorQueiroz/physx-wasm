export interface Body {
  position(): [number, number, number];
}
export interface World {
  addBox(x: number, y: number, z: number, halfExtent?: number): Body;
  step(dt?: number): void;
  dispose(): void;
}
export function createWorld(): Promise<World>;
export function verify(): Promise<void>;
