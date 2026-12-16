---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 18:32:14 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 62 |
| CPU Cores (end) | 63 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 66 |
| Sample Rate | 1.10/sec |
| Health Score | 69% |
| Threads | 9 |
| Allocations | 33 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 10 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (3 unique values: 62-64 cores)</summary>

```
1797463641 62
1797463646 62
1797463651 62
1797463656 62
1797463661 64
1797463666 64
1797463671 64
1797463676 64
1797463681 63
1797463686 63
1797463691 63
1797463696 63
1797463701 63
1797463706 63
1797463711 63
1797463716 63
1797463721 63
1797463726 63
1797463731 63
1797463736 63
```
</details>

---

