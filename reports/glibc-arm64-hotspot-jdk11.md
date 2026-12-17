---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 21:20:02 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 93 |
| Sample Rate | 1.55/sec |
| Health Score | 97% |
| Threads | 10 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 6 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797473766 30
1797473771 30
1797473776 30
1797473781 30
1797473786 30
1797473791 30
1797473796 30
1797473801 30
1797473806 30
1797473811 30
1797473816 30
1797473821 30
1797473826 30
1797473831 30
1797473836 30
1797473841 30
1797473846 30
1797473851 30
1797473856 30
1797473861 30
```
</details>

---

