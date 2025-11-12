export interface TranslationConfig {
  path?: string;
  config?: {
    beamSize?: number;
    normalize?: boolean;
    maxLengthFactor?: number;
  };
  use_gpu?: boolean;
}

export interface TranslationInstance {
  // Instance handle
}

export interface TranslationStatus {
  status: 'unloaded' | 'loaded' | 'active' | 'paused' | 'stopped';
}

export function createInstance(
  handle: any,
  config: TranslationConfig,
  outputCallback: (output: string) => void,
  transitionCallback: (status: TranslationStatus) => void
): TranslationInstance;

export function unload(instance: TranslationInstance): void;
export function load(instance: TranslationInstance, config: TranslationConfig): void;
export function reload(instance: TranslationInstance, config: TranslationConfig): void;
export function activate(instance: TranslationInstance): void;
export function append(instance: TranslationInstance, text: string): void;
export function status(instance: TranslationInstance): TranslationStatus;
export function pause(instance: TranslationInstance): void;
export function stop(instance: TranslationInstance): void;
export function cancel(instance: TranslationInstance): void;
export function destroyInstance(instance: TranslationInstance): void;
export function setLogger(callback: (message: string) => void): void;
export function releaseLogger(): void;
