---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-22 08:24:18 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 23 |
| CPU Cores (end) | 66 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 134 |
| Sample Rate | 2.23/sec |
| Health Score | 139% |
| Threads | 9 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 5 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (3 unique values: 23-66 cores)</summary>

```
1797945593 23
1797945598 23
1797945603 32
1797945608 32
1797945613 32
1797945618 32
1797945623 32
1797945628 32
1797945633 32
1797945638 32
1797945643 32
1797945648 32
1797945653 32
1797945658 32
1797945663 32
1797945668 32
1797945673 32
1797945678 66
1797945683 66
1797945689 66
```
</details>

---

