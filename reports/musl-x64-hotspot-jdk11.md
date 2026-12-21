---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-21 13:35:26 EST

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
| CPU Cores (start) | 50 |
| CPU Cores (end) | 50 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 8 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 7 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (1 unique values: 50-50 cores)</summary>

```
1797877856 50
1797877861 50
1797877866 50
1797877871 50
1797877877 50
1797877882 50
1797877887 50
1797877892 50
1797877897 50
1797877902 50
1797877907 50
1797877912 50
1797877917 50
1797877922 50
1797877927 50
1797877932 50
1797877937 50
1797877942 50
1797877947 50
1797877952 50
```
</details>

---

