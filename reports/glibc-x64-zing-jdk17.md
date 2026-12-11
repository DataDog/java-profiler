---
layout: default
title: glibc-x64-zing-jdk17
---

## glibc-x64-zing-jdk17 - ⚠️ QUARANTINED (non-gating)

**Date:** 2026-12-11 09:08:59 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 50 |
| CPU Cores (end) | 33 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ⚠️
| Metric | Value |
|--------|-------|
| Status | QUARANTINED |
| CPU Samples | 97 |
| Sample Rate | 1.62/sec |
| Health Score | 101% |
| Threads | 0 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ⚠️
| Metric | Value |
|--------|-------|
| Status | QUARANTINED |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 0 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (2 unique values: 33-50 cores)</summary>

```
1796997761 50
1796997766 50
1796997771 50
1796997776 50
1796997781 50
1796997786 50
1796997791 50
1796997796 50
1796997801 50
1796997806 50
1796997811 50
1796997816 33
1796997821 33
1796997826 33
1796997831 33
1796997836 33
1796997841 33
1796997846 33
1796997851 33
1796997856 33
```
</details>

---

