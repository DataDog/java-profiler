---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ⚠️ QUARANTINED (non-gating)

**Date:** 2026-12-10 14:16:04 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 77 |
| CPU Cores (end) | 65 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ⚠️
| Metric | Value |
|--------|-------|
| Status | QUARANTINED |
| CPU Samples | 110 |
| Sample Rate | 1.83/sec |
| Health Score | 114% |
| Threads | 0 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ⚠️
| Metric | Value |
|--------|-------|
| Status | QUARANTINED |
| CPU Samples | 39 |
| Sample Rate | 0.65/sec |
| Health Score | 41% |
| Threads | 0 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (3 unique values: 65-85 cores)</summary>

```
1796929872 77
1796929877 77
1796929882 77
1796929887 77
1796929892 77
1796929897 77
1796929902 77
1796929907 77
1796929912 77
1796929917 77
1796929922 77
1796929927 77
1796929932 85
1796929937 85
1796929942 85
1796929947 85
1796929952 85
1796929957 85
1796929962 85
1796929967 85
```
</details>

---

