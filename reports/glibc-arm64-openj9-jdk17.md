---
layout: default
title: glibc-arm64-openj9-jdk17
---

## glibc-arm64-openj9-jdk17 - ✅ PASS

**Date:** 2026-12-07 06:31:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | openj9 |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 83 |
| Sample Rate | 1.38/sec |
| Health Score | 86% |
| Threads | 11 |
| Allocations | 78 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 242 |
| Sample Rate | 4.03/sec |
| Health Score | 252% |
| Threads | 11 |
| Allocations | 107 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796642734 64
1796642739 64
1796642744 64
1796642749 64
1796642754 64
1796642759 64
1796642764 64
1796642769 64
1796642774 64
1796642779 64
1796642784 64
1796642789 64
1796642794 64
1796642799 64
1796642804 64
1796642809 64
1796642814 64
1796642819 64
1796642824 64
1796642829 64
```
</details>

---

