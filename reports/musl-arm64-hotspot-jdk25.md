---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-18 04:56:17 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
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
| Threads | 8 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 6 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (2 unique values: 46-64 cores)</summary>

```
1797587517 46
1797587522 46
1797587527 46
1797587532 46
1797587537 46
1797587542 46
1797587547 46
1797587552 46
1797587557 46
1797587562 46
1797587567 46
1797587572 46
1797587577 46
1797587582 64
1797587587 64
1797587592 64
1797587597 64
1797587603 64
1797587608 64
1797587613 64
```
</details>

---

