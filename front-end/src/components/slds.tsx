// Componentes React com o markup do Salesforce Lightning Design System (SLDS 1).
// O CSS oficial (@salesforce-ux/design-system) faz o estilo; aqui só montamos
// as classes slds-* como em https://v1.lightningdesignsystem.com/components.
import standardSprite from "@salesforce-ux/design-system/assets/icons/standard-sprite/svg/symbols.svg?url";
import utilitySprite from "@salesforce-ux/design-system/assets/icons/utility-sprite/svg/symbols.svg?url";
import { useId, type ButtonHTMLAttributes, type ReactNode } from "react";

type IconSize = "xx-small" | "x-small" | "small" | "medium";

// ícone utilitário (monocromático, herda a cor do texto)
export function Icon({ name, size = "x-small", className = "" }: { name: string; size?: IconSize; className?: string }) {
  return (
    <svg className={`slds-icon slds-icon_${size} slds-icon-text-default sim-icon ${className}`} aria-hidden="true">
      <use href={`${utilitySprite}#${name}`} />
    </svg>
  );
}

// ícone "standard": o quadrado colorido que identifica objetos no Lightning
export function StandardIcon({ name, size = "small", className = "" }: { name: string; size?: IconSize; className?: string }) {
  return (
    <span className={`slds-icon_container slds-icon-standard-${name.replace(/_/g, "-")} ${className}`}>
      <svg className={`slds-icon slds-icon_${size}`} aria-hidden="true">
        <use href={`${standardSprite}#${name}`} />
      </svg>
    </span>
  );
}

function ButtonIcon({ name, position }: { name: string; position?: "left" }) {
  return (
    <svg className={`slds-button__icon ${position ? `slds-button__icon_${position}` : ""}`} aria-hidden="true">
      <use href={`${utilitySprite}#${name}`} />
    </svg>
  );
}

type ButtonVariant = "neutral" | "brand" | "destructive" | "base";

interface ButtonProps extends ButtonHTMLAttributes<HTMLButtonElement> {
  variant?: ButtonVariant;
  icon?: string;
  selected?: boolean;
}

export function Button({ variant = "neutral", icon, selected, children, className = "", ...rest }: ButtonProps) {
  const variantClass = variant === "base" ? "" : `slds-button_${variant}`;
  return (
    <button type="button" className={`slds-button ${variantClass} ${selected ? "slds-is-selected" : ""} ${className}`} {...rest}>
      {icon && <ButtonIcon name={icon} position={children ? "left" : undefined} />}
      {children}
    </button>
  );
}

// botão só com ícone; o rótulo vai para leitores de tela e para o tooltip nativo
export function IconButton({
  icon,
  label,
  variant = "border-filled",
  className = "",
  ...rest
}: ButtonHTMLAttributes<HTMLButtonElement> & { icon: string; label: string; variant?: "border-filled" | "brand" | "bare" }) {
  return (
    <button
      type="button"
      className={`slds-button slds-button_icon ${variant === "bare" ? "" : `slds-button_icon-${variant}`} ${className}`}
      title={label}
      {...rest}
    >
      <ButtonIcon name={icon} />
      <span className="slds-assistive-text">{label}</span>
    </button>
  );
}

export type BadgeVariant = "default" | "success" | "warning" | "error" | "inverse" | "lightest" | "info";

export function Badge({ variant = "default", icon, children }: { variant?: BadgeVariant; icon?: string; children: ReactNode }) {
  const cls =
    variant === "default"
      ? ""
      : variant === "inverse" || variant === "lightest"
        ? `slds-badge_${variant}`
        : `slds-theme_${variant}`;
  return (
    <span className={`slds-badge ${cls}`}>
      {icon && (
        <span className="slds-badge__icon slds-badge__icon_left">
          <span className="slds-icon_container">
            <svg className="slds-icon slds-icon_xx-small sim-badge-icon" aria-hidden="true">
              <use href={`${utilitySprite}#${icon}`} />
            </svg>
          </span>
        </span>
      )}
      {children}
    </span>
  );
}

const NOTIFY_ICONS = { info: "info", success: "success", warning: "warning", error: "error" };

// notificação no fluxo da página (scoped notification)
export function Notification({
  variant = "info",
  title,
  children,
}: {
  variant?: keyof typeof NOTIFY_ICONS;
  title?: string;
  children: ReactNode;
}) {
  return (
    <div
      className={`slds-scoped-notification slds-media slds-media_center sim-notify sim-notify-${variant}`}
      role={variant === "error" ? "alert" : "status"}
    >
      <div className="slds-media__figure">
        <span className="slds-icon_container">
          <svg className="slds-icon slds-icon_small sim-notify-icon" aria-hidden="true">
            <use href={`${utilitySprite}#${NOTIFY_ICONS[variant]}`} />
          </svg>
        </span>
      </div>
      <div className="slds-media__body">
        {title && <h2 className="slds-text-heading_small">{title}</h2>}
        <div>{children}</div>
      </div>
    </div>
  );
}

export function Card({
  title,
  icon,
  description,
  actions,
  children,
  className = "",
  flush = false,
}: {
  title?: ReactNode;
  icon?: string;
  description?: ReactNode;
  actions?: ReactNode;
  children: ReactNode;
  className?: string;
  flush?: boolean;
}) {
  return (
    <article className={`slds-card sim-card ${className}`}>
      {(title || actions) && (
        <div className="slds-card__header slds-grid">
          <header className="slds-media slds-media_center slds-has-flexi-truncate">
            {icon && (
              <div className="slds-media__figure">
                <StandardIcon name={icon} />
              </div>
            )}
            <div className="slds-media__body">
              {title && <h2 className="slds-card__header-title sim-card-title">{title}</h2>}
              {description && <p className="slds-text-body_small slds-text-color_weak sim-card-description">{description}</p>}
            </div>
            {actions && <div className="slds-no-flex">{actions}</div>}
          </header>
        </div>
      )}
      <div className={`slds-card__body ${flush ? "" : "slds-card__body_inner"}`}>{children}</div>
    </article>
  );
}

export function FormGroup({
  label,
  description,
  children,
  id,
}: {
  label: string;
  description?: ReactNode;
  children: ReactNode;
  id: string;
}) {
  return (
    <div className="slds-form-element">
      <label className="slds-form-element__label" htmlFor={id}>
        {label}
      </label>
      <div className="slds-form-element__control">{children}</div>
      {description && <div className="slds-text-body_small slds-text-color_weak sim-help">{description}</div>}
    </div>
  );
}

export function NumberInput({
  id,
  value,
  min = 0,
  onChange,
  disabled,
  "aria-label": ariaLabel,
  width,
}: {
  id?: string;
  value: number;
  min?: number;
  onChange: (v: number) => void;
  disabled?: boolean;
  "aria-label"?: string;
  width?: "xs" | "full";
}) {
  return (
    <input
      id={id}
      className={`slds-input ${width === "xs" ? "sim-input-xs" : ""}`}
      type="number"
      inputMode="numeric"
      min={min}
      step={1}
      value={Number.isFinite(value) ? value : ""}
      disabled={disabled}
      aria-label={ariaLabel}
      onChange={(e) => {
        const v = e.target.valueAsNumber;
        onChange(Number.isNaN(v) ? min : Math.max(min, Math.trunc(v)));
      }}
    />
  );
}

export function Select<T extends string>({
  id,
  value,
  options,
  onChange,
  disabled,
}: {
  id: string;
  value: T;
  options: Array<{ value: T; label: string }>;
  onChange: (v: T) => void;
  disabled?: boolean;
}) {
  return (
    <div className="slds-select_container">
      <select id={id} className="slds-select" value={value} disabled={disabled} onChange={(e) => onChange(e.target.value as T)}>
        {options.map((o) => (
          <option key={o.value} value={o.value}>
            {o.label}
          </option>
        ))}
      </select>
    </div>
  );
}

export function Toggle({
  label,
  description,
  checked,
  onChange,
}: {
  label: string;
  description?: ReactNode;
  checked: boolean;
  onChange: (v: boolean) => void;
}) {
  const id = useId();
  return (
    <div className="slds-form-element">
      <label className="slds-checkbox_toggle slds-grid sim-toggle">
        <span className="slds-form-element__label slds-m-bottom_none">{label}</span>
        <input type="checkbox" checked={checked} aria-describedby={id} onChange={(e) => onChange(e.target.checked)} />
        <span id={id} className="slds-checkbox_faux_container" aria-live="assertive">
          <span className="slds-checkbox_faux" />
          <span className="slds-checkbox_on">Ligada</span>
          <span className="slds-checkbox_off">Desligada</span>
        </span>
      </label>
      {description && <div className="slds-text-body_small slds-text-color_weak sim-help">{description}</div>}
    </div>
  );
}

// grupo de botões de rádio do SLDS (equivalente ao controle segmentado)
export function SegmentedControl<T extends string>({
  value,
  options,
  onChange,
  label,
  hideLabel = false,
}: {
  value: T;
  options: Array<{ value: T; label: string }>;
  onChange: (v: T) => void;
  label: string;
  hideLabel?: boolean;
}) {
  const name = useId();
  return (
    <fieldset className="slds-form-element">
      <legend className={`slds-form-element__legend slds-form-element__label ${hideLabel ? "slds-assistive-text" : ""}`}>
        {label}
      </legend>
      <div className="slds-form-element__control">
        <div className="slds-radio_button-group">
          {options.map((o) => (
            <span key={o.value} className="slds-button slds-radio_button">
              <input
                type="radio"
                name={name}
                id={`${name}-${o.value}`}
                value={o.value}
                checked={o.value === value}
                onChange={() => onChange(o.value)}
              />
              <label className="slds-radio_button__label" htmlFor={`${name}-${o.value}`}>
                <span className="slds-radio_faux">{o.label}</span>
              </label>
            </span>
          ))}
        </div>
      </div>
    </fieldset>
  );
}

export function Spinner({ label = "Carregando" }: { label?: string }) {
  return (
    <span className="sim-spinner-wrap">
      <span role="status" className="slds-spinner slds-spinner_x-small slds-spinner_brand">
        <span className="slds-assistive-text">{label}</span>
        <span className="slds-spinner__dot-a" />
        <span className="slds-spinner__dot-b" />
      </span>
    </span>
  );
}

export function ProgressBar({ value, color, label }: { value: number; color?: string; label: string }) {
  return (
    <div
      className="slds-progress-bar slds-progress-bar_circular sim-progress"
      role="progressbar"
      aria-valuemin={0}
      aria-valuemax={100}
      aria-valuenow={Math.round(value)}
      aria-label={label}
      title={label}
    >
      <span className="slds-progress-bar__value" style={{ width: `${value}%`, background: color }} />
    </div>
  );
}

export function EmptyState({ illustration, title, children }: { illustration?: ReactNode; title: string; children?: ReactNode }) {
  return (
    <div className="slds-illustration slds-illustration_small sim-empty">
      {illustration}
      <div className="slds-text-longform">
        <h3 className="slds-text-heading_medium">{title}</h3>
        {children && <p className="slds-text-body_regular">{children}</p>}
      </div>
    </div>
  );
}
