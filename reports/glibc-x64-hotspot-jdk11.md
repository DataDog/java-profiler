---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-13 20:31:12 EST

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
| CPU Cores (start) | 23 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 122 |
| Sample Rate | 2.03/sec |
| Health Score | 127% |
| Threads | 11 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 5 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (2 unique values: 23-42 cores)</summary>

```
1797211643 23
1797211648 23
1797211653 23
1797211658 23
1797211663 23
1797211668 23
1797211673 23
1797211678 23
1797211683 23
1797211688 42
1797211693 42
1797211698 42
1797211703 42
1797211708 42
1797211713 42
1797211718 42
1797211723 42
1797211728 42
1797211733 42
1797211738 42
```
</details>

---

