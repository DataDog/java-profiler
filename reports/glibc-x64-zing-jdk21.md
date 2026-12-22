---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-22 07:16:48 EST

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
| CPU Cores (start) | 55 |
| CPU Cores (end) | 63 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 105 |
| Sample Rate | 1.75/sec |
| Health Score | 109% |
| Threads | 8 |
| Allocations | 48 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 7 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (5 unique values: 55-96 cores)</summary>

```
1797941535 55
1797941540 55
1797941545 64
1797941550 64
1797941555 64
1797941560 64
1797941565 64
1797941571 68
1797941576 68
1797941581 68
1797941586 68
1797941591 68
1797941596 68
1797941601 68
1797941606 68
1797941611 68
1797941616 68
1797941621 68
1797941626 68
1797941631 96
```
</details>

---

