---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 12:43:51 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 65 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 79 |
| Sample Rate | 1.32/sec |
| Health Score | 82% |
| Threads | 10 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 5 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (3 unique values: 64-66 cores)</summary>

```
1797442767 65
1797442772 65
1797442777 65
1797442782 65
1797442787 65
1797442792 65
1797442797 65
1797442802 66
1797442807 66
1797442812 66
1797442817 66
1797442822 66
1797442827 66
1797442832 66
1797442837 66
1797442842 66
1797442847 66
1797442852 66
1797442857 66
1797442862 66
```
</details>

---

