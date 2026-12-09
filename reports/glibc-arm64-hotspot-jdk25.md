---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 00:06:35 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 18 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 77 |
| Sample Rate | 1.28/sec |
| Health Score | 80% |
| Threads | 10 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 6 |
| Allocations | 25 |

<details>
<summary>CPU Timeline (2 unique values: 18-30 cores)</summary>

```
1796792587 30
1796792592 30
1796792597 30
1796792602 30
1796792607 30
1796792612 30
1796792617 30
1796792622 30
1796792627 30
1796792632 30
1796792637 30
1796792642 30
1796792647 30
1796792652 30
1796792657 30
1796792662 30
1796792667 30
1796792672 30
1796792677 30
1796792682 30
```
</details>

---

