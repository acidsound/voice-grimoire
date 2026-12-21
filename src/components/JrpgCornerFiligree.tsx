/**
 * Subtle gold corner ornament brackets for HD-2D JRPG window frames.
 */
export function JrpgCornerFiligree() {
  const cornerCls = 'pointer-events-none absolute h-3.5 w-3.5 text-[#f2d593]/85';
  const svgContent = (
    <svg viewBox="0 0 16 16" fill="none" className="h-full w-full" aria-hidden="true">
      <path d="M1 12V1H12" stroke="currentColor" strokeWidth="1.5" />
      <rect x="2.5" y="2.5" width="3" height="3" transform="rotate(45 4 4)" fill="currentColor" />
    </svg>
  );

  return (
    <>
      <span className={`${cornerCls} -top-[2px] -left-[2px]`}>{svgContent}</span>
      <span className={`${cornerCls} -top-[2px] -right-[2px] scale-x-[-1]`}>{svgContent}</span>
      <span className={`${cornerCls} -bottom-[2px] -left-[2px] scale-y-[-1]`}>{svgContent}</span>
      <span className={`${cornerCls} -bottom-[2px] -right-[2px] scale-[-1]`}>{svgContent}</span>
    </>
  );
}
