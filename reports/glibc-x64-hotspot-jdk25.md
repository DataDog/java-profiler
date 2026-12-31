---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-31 09:08:00 EST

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
| CPU Cores (start) | 75 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 60 |
| Sample Rate | 1.00/sec |
| Health Score | 62% |
| Threads | 8 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 5 |
| Sample Rate | 0.08/sec |
| Health Score | 5% |
| Threads | 5 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (3 unique values: 75-96 cores)</summary>

```
1798725855 75
1798725860 96
1798725865 96
1798725870 96
1798725875 96
1798725880 94
1798725885 94
1798725890 94
1798725895 94
1798725900 94
1798725905 94
1798725910 94
1798725915 94
1798725920 96
1798725925 96
1798725930 96
1798725936 96
1798725941 96
1798725946 96
1798725951 96
```
</details>

---

