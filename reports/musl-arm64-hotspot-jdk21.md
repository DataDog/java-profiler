---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 12:00:16 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 81 |
| Sample Rate | 1.35/sec |
| Health Score | 84% |
| Threads | 10 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 8 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1797958482 64
1797958487 64
1797958492 64
1797958497 64
1797958502 64
1797958507 64
1797958512 64
1797958517 64
1797958522 64
1797958527 64
1797958532 64
1797958537 64
1797958542 64
1797958547 64
1797958552 64
1797958557 64
1797958562 64
1797958567 64
1797958572 64
1797958577 64
```
</details>

---

