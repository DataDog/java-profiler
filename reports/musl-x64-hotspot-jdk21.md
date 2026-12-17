---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-17 00:21:29 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 67 |
| CPU Cores (end) | 68 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 142 |
| Sample Rate | 2.37/sec |
| Health Score | 148% |
| Threads | 10 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 5 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (3 unique values: 67-70 cores)</summary>

```
1797484607 67
1797484612 67
1797484617 67
1797484622 67
1797484627 67
1797484632 67
1797484637 67
1797484642 67
1797484647 67
1797484652 67
1797484657 67
1797484662 67
1797484667 67
1797484672 67
1797484677 67
1797484683 67
1797484688 67
1797484693 67
1797484698 67
1797484703 70
```
</details>

---

