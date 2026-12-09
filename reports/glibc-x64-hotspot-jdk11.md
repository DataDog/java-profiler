---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 00:06:36 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 55 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 165 |
| Sample Rate | 2.75/sec |
| Health Score | 172% |
| Threads | 11 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 43 |
| Sample Rate | 0.72/sec |
| Health Score | 45% |
| Threads | 10 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (4 unique values: 55-65 cores)</summary>

```
1796792577 55
1796792582 55
1796792587 55
1796792592 55
1796792597 55
1796792602 65
1796792607 65
1796792612 65
1796792617 65
1796792622 62
1796792627 62
1796792632 62
1796792637 62
1796792642 62
1796792647 62
1796792652 62
1796792657 62
1796792662 62
1796792667 62
1796792672 62
```
</details>

---

