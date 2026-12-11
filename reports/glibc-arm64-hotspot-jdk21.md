---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 09:11:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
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
| CPU Samples | 91 |
| Sample Rate | 1.52/sec |
| Health Score | 95% |
| Threads | 11 |
| Allocations | 50 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1796998090 30
1796998095 30
1796998101 30
1796998106 30
1796998111 30
1796998116 30
1796998121 30
1796998126 30
1796998131 30
1796998136 30
1796998141 30
1796998146 30
1796998151 30
1796998156 30
1796998161 30
1796998166 30
1796998171 30
1796998176 30
1796998181 30
1796998186 30
```
</details>

---

